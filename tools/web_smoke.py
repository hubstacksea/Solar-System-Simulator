#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""ブラウザ版をヘッドレスの Chrome で開いて、スクリーンショットとコンソールの出力を保存する（動作確認用）。

Chrome の DevTools プロトコルを標準ライブラリだけで話す（WebSocket も自前）。WebGL2 はソフトウェア描画
（SwiftShader）で動かす（環境変数 WEB_SMOKE_GPU=1 なら、この PC の GPU（OpenGL）で描く。SwiftShader では地上・海面の
近くの場面（打ち上げ・着水）で 1 フレームに数十秒かかり、画面を撮れない）。各 URL について、起動（raylib の初期化のログ）を待ってから指定の秒数ごとに画面を撮る。
起動しなかった URL、ページで捕まえられなかった例外、撮れなかった画面、log の操作で出なかった行、取得に失敗した後から読むデータがあれば
終了コード 1。
後から読むデータ（地図など）がページを開いてから全部届くまでの秒数（assets=。開いている間に届かなければ -）と、近づいた時だけ
取得するデータ（月・火星の細かい標高）が頼んでから届くまでの秒数も表示する（アプリのログの "ASSETS:" の行から）。

使い方: python3 tools/web_smoke.py <出力ディレクトリ> <ページの URL> [<クエリ>[|<操作>] ...]
  例: python3 tools/web_smoke.py shots-web http://localhost:8000/ "" "?voyage=BepiColombo&scene=arrive"
操作（クエリの後ろに | で区切って ; でつなぐ）を書くと、決まった秒数ごとに撮る代わりに、起動してから順に行う:
  wait:<秒>  shot:<名前>  js:<JavaScript（; は使えない）>  key:<キー>（Enter / BracketRight / BracketLeft / KeyP / F3 など）
  click:<x>,<y>  drag:<x1>,<y1>,<x2>,<y2>（x は 1 以下なら画面の幅に対する割合、y は負なら下端からのピクセル）
  log:<文字列>（アプリのログにその文字列を含む行が出るまで待つ。LOG_TIMEOUT 秒たっても出なければ失敗）
  例: "?voyage=BepiColombo&scene=7|wait:15;shot:before;click:0.5,-41;wait:3;shot:after"
環境変数 CHROME で Chrome の実行ファイルを指定できる（既定は google-chrome）
"""
import base64
import json
import os
import re
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.request

SHOT_AT = (20, 40)          # 起動から何秒後に撮るか
# キー・ボタンは、押してからページが 2 フレーム描くのを待って離す（アプリは毎フレームの押下の変化で判定する。
# ヘッドレスの Chrome はソフトウェア描画で 1 フレームが 1 秒近くかかり、時間で待つと押す・離すが同じフレームに入る）
HOLD_FRAMES = 2
BOOT_TIMEOUT = 120          # 起動を待つ最長の秒数
# 起動してから、撮る・操作の時間に加えて待つ最長の秒数（重い場面ではソフトウェア描画で画面が届くのが遅れる。冥王星の地表の
# 近くでは、撮るのを頼んでから届くまで 60〜120 秒かかった。以前はページを開いた時刻から 170 秒で打ち切っていて、40 秒の画面が
# 撮れないことがあった）
FINISH_TIMEOUT = 300
LOG_TIMEOUT = 240           # log: の操作で待つ最長の秒数


# キー: (key, code, 仮想キーコード, 入力される文字)
KEYS = {"Enter": ("Enter", "Enter", 13, "\r"), "BracketRight": ("]", "BracketRight", 221, "]"),
        "BracketLeft": ("[", "BracketLeft", 219, "["), "KeyP": ("p", "KeyP", 80, "p"), "F3": ("F3", "F3", 114, ""),
        "Escape": ("Escape", "Escape", 27, ""), "ArrowLeft": ("ArrowLeft", "ArrowLeft", 37, ""),
        "ArrowRight": ("ArrowRight", "ArrowRight", 39, ""), "KeyR": ("r", "KeyR", 82, "r")}


class WebSocket:
    def __init__(self, url):
        assert url.startswith("ws://")
        hostport, path = url[5:].split("/", 1)
        host, port = hostport.split(":")
        self.sock = socket.create_connection((host, int(port)), timeout=30)
        key = base64.b64encode(os.urandom(16)).decode()
        self.sock.sendall(("GET /%s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                           "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n" % (path, hostport, key)).encode())
        head = b""
        while b"\r\n\r\n" not in head:
            head += self.sock.recv(1)
        if b" 101 " not in head.split(b"\r\n")[0]:
            raise RuntimeError(head.decode(errors="replace"))
        self.buf = b""
        self.msg = b""   # 続きのフレームを待っているメッセージ

    def send(self, text):
        data = text.encode()
        mask = os.urandom(4)
        n = len(data)
        hdr = bytes([0x81]) + (bytes([0x80 | n]) if n < 126 else bytes([0x80 | 126]) + struct.pack(">H", n) if n < 65536
                                else bytes([0x80 | 127]) + struct.pack(">Q", n))
        self.sock.sendall(hdr + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))

    def _frame(self):
        """受け取り済みのデータの先頭の、そろったフレーム (b0, 中身)。まだそろっていなければ None（データは消さない）"""
        if len(self.buf) < 2:
            return None
        b0, b1 = self.buf[0], self.buf[1]
        n, at = b1 & 0x7F, 2
        if n == 126:
            if len(self.buf) < 4:
                return None
            n, at = struct.unpack(">H", self.buf[2:4])[0], 4
        elif n == 127:
            if len(self.buf) < 10:
                return None
            n, at = struct.unpack(">Q", self.buf[2:10])[0], 10
        if len(self.buf) < at + n:
            return None
        payload, self.buf = self.buf[at:at + n], self.buf[at + n:]
        return b0, payload

    def recv(self, timeout):
        """1 つのメッセージ（テキスト）。timeout 秒で None。途中まで届いたメッセージは次に呼んだ時に続ける
        （大きなスクリーンショットが届く途中で待ちを打ち切って、フレームの見出しを読み捨てると、その後のデータの区切りを見失っていた）"""
        end = time.time() + timeout
        while True:
            f = self._frame()
            if f is None:
                left = end - time.time()
                if left <= 0:
                    return None
                self.sock.settimeout(left)
                try:
                    chunk = self.sock.recv(1 << 16)
                except socket.timeout:
                    return None
                if not chunk:
                    raise ConnectionError("closed")
                self.buf += chunk
                continue
            b0, payload = f
            if b0 & 0x0F == 9:   # ping
                continue
            self.msg += payload
            if b0 & 0x80:
                msg, self.msg = self.msg, b""
                return msg.decode(errors="replace")


def main():
    out, base, queries = sys.argv[1], sys.argv[2], sys.argv[3:] or [""]
    os.makedirs(out, exist_ok=True)
    chrome = os.environ.get("CHROME") or shutil.which("google-chrome") or shutil.which("chromium")
    prof = tempfile.mkdtemp()
    port = 9300 + os.getpid() % 500
    gl = ["--use-angle=gl", "--use-gl=angle"] if os.environ.get("WEB_SMOKE_GPU") == "1" else ["--use-angle=swiftshader", "--enable-unsafe-swiftshader"]
    proc = subprocess.Popen([chrome, "--headless=new", "--no-sandbox", *gl,
                             "--ignore-gpu-blocklist", "--window-size=1280,720", "--remote-debugging-port=%d" % port,
                             "--user-data-dir=" + prof, "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    failed = 0
    try:
        for _ in range(100):
            try:
                pages = json.load(urllib.request.urlopen("http://127.0.0.1:%d/json" % port, timeout=2))
                if any(p["type"] == "page" for p in pages):
                    break
            except OSError:
                pass
            time.sleep(0.2)
        ws = WebSocket(next(p for p in pages if p["type"] == "page")["webSocketDebuggerUrl"])
        mid = [0]

        def call(method, **params):
            mid[0] += 1
            ws.send(json.dumps({"id": mid[0], "method": method, "params": params}))
            return mid[0]

        def evaluate(expr):
            return call("Runtime.evaluate", expression=expr, returnByValue=True)

        backlog = []   # フレームを待つ間に届いた、ほかのメッセージ

        def wait_reply(i, timeout=60):
            """呼び出し i の結果が届くまで待つ（その間に届いたほかのメッセージは後で処理する）。timeout 秒何も届かなければ None"""
            while True:
                m = ws.recv(timeout)
                if m is None:
                    return None
                msg = json.loads(m)
                if msg.get("id") == i:
                    return msg
                backlog.append(m)

        def wait_frames(n):
            """ページが n フレーム描くまで待つ"""
            wait_reply(call("Runtime.evaluate", awaitPromise=True, returnByValue=True,
                            expression="new Promise(r => { let k = %d; const f = () => (--k > 0 ? requestAnimationFrame(f) : r(1)); "
                                       "requestAnimationFrame(f); })" % n))

        # 描いている WebGL の実体（GPU で描くつもりが SwiftShader に落ちていないかを見分ける）
        msg = wait_reply(evaluate("(() => { const g = document.createElement('canvas').getContext('webgl2'); "
                                  "const x = g && g.getExtension('WEBGL_debug_renderer_info'); "
                                  "return g ? (x ? g.getParameter(x.UNMASKED_RENDERER_WEBGL) : 'webgl2') : 'no webgl2'; })()"))
        print("WebGL:", msg["result"]["result"].get("value") if msg and "result" in msg else "?", flush=True)
        for k, spec in enumerate(queries):
            q, _, script = spec.partition("|")
            actions = [a for a in script.split(";") if a] if script else []
            name = "page%d" % k
            log = []
            call("Runtime.enable")
            call("Log.enable")
            call("Page.enable")
            call("Page.navigate", url=base + q)
            t0 = time.time()
            booted = None
            shots = [] if actions else list(SHOT_AT)
            pending = {}
            size_id = None
            size = (1280, 720)
            next_at = None   # 次の操作を行う時刻
            errors = 0
            lost = []   # 操作の shot で撮れなかった画面・log で出なかった行
            log_wait = {}   # log の操作を待ち始めた時刻
            limit = max(SHOT_AT) + FINISH_TIMEOUT + sum(float(a[5:]) for a in actions if a.startswith("wait:")) + \
                LOG_TIMEOUT * sum(a.startswith("log:") for a in actions)
            while (time.time() - t0 < BOOT_TIMEOUT) if booted is None else (time.time() - booted < limit):
                if booted is not None and shots and time.time() - booted >= shots[0]:
                    pending[call("Page.captureScreenshot", format="png")] = "%s_%ds.png" % (name, shots.pop(0))
                if booted is not None and actions and size_id is None:
                    size_id = evaluate("[window.innerWidth, window.innerHeight]")
                    next_at = time.time()
                while booted is not None and actions and next_at is not None and time.time() >= next_at:
                    kind, _, arg = actions.pop(0).partition(":")
                    log.append("[action] %s:%s" % (kind, arg))
                    nums = [float(x) for x in arg.split(",")] if kind in ("click", "drag") else []
                    px = lambda x: x * size[0] if x <= 1 else x
                    py = lambda y: size[1] + y if y < 0 else y
                    if kind == "wait":
                        next_at = time.time() + float(arg)
                    elif kind == "log":   # アプリのログにこの行が出るまで待つ
                        if any(arg in line for line in log if not line.startswith("[action]")):
                            continue
                        if time.time() - log_wait.setdefault(arg, time.time()) < LOG_TIMEOUT:
                            actions.insert(0, "log:" + arg)
                            log.pop()   # 待つ間は [action] の行を重ねない
                            next_at = time.time() + 0.5
                        else:
                            lost.append("log:" + arg)
                    elif kind == "js":   # ページで JavaScript を実行する（確認用）
                        evaluate(arg)
                    elif kind == "shot":   # 撮り終わるまで次の操作に進まない
                        msg = wait_reply(call("Page.captureScreenshot", format="png"), FINISH_TIMEOUT)
                        if msg and "result" in msg:
                            with open(os.path.join(out, "%s_%s.png" % (name, arg)), "wb") as f:
                                f.write(base64.b64decode(msg["result"]["data"]))
                        else:
                            lost.append("%s_%s.png" % (name, arg))
                    elif kind == "key":
                        key, code, vk, text = KEYS[arg]
                        # 文字の出るキーは keyDown（text 付き）、出ないキーは rawKeyDown（Puppeteer と同じ）
                        down = dict(type="keyDown", text=text) if text else dict(type="rawKeyDown")
                        call("Input.dispatchKeyEvent", key=key, code=code, windowsVirtualKeyCode=vk, nativeVirtualKeyCode=vk, **down)
                        wait_frames(HOLD_FRAMES)
                        call("Input.dispatchKeyEvent", type="keyUp", key=key, code=code, windowsVirtualKeyCode=vk, nativeVirtualKeyCode=vk)
                    elif kind == "click":
                        x, y = px(nums[0]), py(nums[1])
                        call("Input.dispatchMouseEvent", type="mouseMoved", x=x, y=y)
                        for t in ("mousePressed", "mouseReleased"):
                            call("Input.dispatchMouseEvent", type=t, x=x, y=y, button="left", clickCount=1)
                            if t == "mousePressed":
                                wait_frames(HOLD_FRAMES)
                    elif kind == "drag":   # 5 回に分けて、1 フレームずつ動かす
                        x1, y1, x2, y2 = px(nums[0]), py(nums[1]), px(nums[2]), py(nums[3])
                        call("Input.dispatchMouseEvent", type="mousePressed", x=x1, y=y1, button="left", clickCount=1)
                        wait_frames(HOLD_FRAMES)
                        for i in range(1, 6):
                            call("Input.dispatchMouseEvent", type="mouseMoved", x=x1 + (x2 - x1) * i / 5,
                                 y=y1 + (y2 - y1) * i / 5, button="left", buttons=1)
                            wait_frames(1)
                        call("Input.dispatchMouseEvent", type="mouseReleased", x=x2, y=y2, button="left", clickCount=1)
                if booted is not None and not shots and not actions and not pending:
                    break
                if booted is None and time.time() - t0 > BOOT_TIMEOUT:
                    break
                m = backlog.pop(0) if backlog else ws.recv(0.5)
                if m is None:
                    continue
                msg = json.loads(m)
                if msg.get("id") == size_id and size_id is not None:
                    size = tuple(msg["result"]["result"]["value"])
                    continue
                if msg.get("id") in pending:
                    with open(os.path.join(out, pending.pop(msg["id"])), "wb") as f:
                        f.write(base64.b64decode(msg["result"]["data"]))
                    continue
                meth = msg.get("method", "")
                p = msg.get("params", {})
                if meth == "Runtime.consoleAPICalled":
                    text = " ".join(str(a.get("value", a.get("description", ""))) for a in p.get("args", []))
                    log.append("[%s] %s" % (p.get("type"), text))
                    if booted is None and "Initializing raylib" in text:
                        booted = time.time()
                elif meth == "Runtime.exceptionThrown":
                    d = p.get("exceptionDetails", {})
                    log.append("[exception] %s %s" % (d.get("text", ""), d.get("exception", {}).get("description", "")))
                    errors += 1
                elif meth == "Log.entryAdded":
                    e = p.get("entry", {})
                    log.append("[%s] %s %s" % (e.get("level"), e.get("text"), e.get("url", "")))
            missing = ["%ds" % t for t in shots] + list(pending.values()) + lost   # 撮れなかった画面
            if missing:
                log.append("[smoke] screenshots not taken / log lines not seen: " + " ".join(missing))
            with open(os.path.join(out, name + ".log"), "w", encoding="utf-8") as f:
                f.write("URL: %s\n" % (base + q) + "\n".join(log) + "\n")
            # 後から読むデータの届いた時間（embedded_assets_files.cpp のログ）
            text = "\n".join(log)
            m = re.search(r"ASSETS: all \d+ deferred files arrived ([\d.]+) s after the page opened \((\d+) failed\)", text)
            assets = "%ss" % m.group(1) if m else "-"
            lost_files = int(m.group(2)) if m else 0
            ondemand = " ".join("%s:%ss" % (a, b) for a, b in re.findall(r"ASSETS: (\S+) arrived ([\d.]+) s after it was requested", text))
            ok = booted is not None and errors == 0 and not actions and not missing and lost_files == 0
            failed += not ok
            print("%-8s %s  booted=%s  exceptions=%d  missing=%d  assets=%s%s%s  %s" % (
                name, "OK" if ok else "FAIL", booted is not None, errors, len(missing), assets,
                " (%d failed)" % lost_files if lost_files else "", "  on-demand " + ondemand if ondemand else "", base + q), flush=True)
    finally:
        proc.terminate()
        try:
            proc.wait(10)
        except subprocess.TimeoutExpired:
            proc.kill()
        shutil.rmtree(prof, ignore_errors=True)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
