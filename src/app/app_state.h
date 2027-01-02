// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// アプリ全体の状態 (App)。
// main.cpp の一部で、main.cpp が決まった順に読み込む（単体ではコンパイルしない）

// ---------------------------------------------------------------- アプリ本体
// 天文イベント（日食・月食・木星面の衛星の影の通過・太陽面通過・惑星の接近・衝）、彗星、探査機のできごと
enum EventKind { EV_SOLAR_TOTAL, EV_SOLAR_ANNULAR, EV_SOLAR_PARTIAL, EV_LUNAR_TOTAL, EV_LUNAR_PARTIAL, EV_SHADOW,
                 EV_TRANSIT, EV_CONJ, EV_OPPOSITION, EV_PERIHELION, EV_COMET_EARTH, EV_ECLIPSE_GROUND, EV_METEOR,
                 EV_PERIASTRON, EV_VIEW,   // 連星の近星点通過（body: 主星, body2: 伴星）、ツアーの眺め（body の近くから body2 の方を見る）
                 EV_HISTORY,               // 歴史上の日食・月食（moon: HISTORY の番号、body2: 食の種類、lat・lon: 史実の場所）
                 EV_FLYBY, EV_ARRIVE, EV_END, EV_IMPACT, EV_VOYAGE,
                 EV_APOLLO,                // アポロ計画・アルテミス計画の飛行（moon: APOLLO_MISSIONS の番号）
                 EV_LANDING };             // 着陸機の着地（ホイヘンス。probe: 着陸機, body: 降りる天体）
static const int EV_PAGES = 7;   // イベント一覧のページの数
struct AstroEvent {
    int kind = 0;
    double t = 0;          // 最大の時刻（J2000 からの日数）
    int moon = -1;         // 影の通過: 影を落とす衛星
    double lat = 0, lon = 0;  // 日食: 食の中心（地球の緯度・経度 deg）
    int probe = -1, body = -1;  // 探査機のできごと: 探査機と惑星の番号。ほかは主な天体（太陽面通過・衝の惑星、彗星）
    int body2 = -1;             // 惑星の接近: もう一方の惑星。地上から見る日食: 元の日食の種類
    double dist = 0;            // 最接近: 惑星の中心からの距離 km。彗星: 太陽か地球からの距離 km、
                                // 太陽面通過: 太陽の中心からの距離（太陽の半径が 1）、接近: 角距離 deg、衝: 地球からの距離 km
};

// 探査機の旅（src/app/voyage.h）の場面
enum VoyageStepKind { VS_LAUNCH, VS_ESCAPE, VS_SWINGBY, VS_FLYBY, VS_NEAR, VS_TARGET_EARTH, VS_ARRIVE,
                      VS_APOLLO,     // アポロ計画のできごと（count: APOLLO_MISSIONS の events の番号）
                      VS_SCENE };    // 探査機の旅の場面（count: VOYAGE_SCENES の番号）
struct VoyageStep {
    int kind = VS_LAUNCH;
    double t = 0;
    int body = -1;
    double dist = 0;          // km（中心から）
    double vIn = 0, vOut = 0; // スイングバイの前後の太陽に対する速さ km/s
    int count = 0;            // 到着: スイングバイの回数
    int evKind = EV_ARRIVE;   // 到着: 到着の種類
    int mapBody = -1;         // 右上の拡大図の中心にする天体（-1: body）
    int follow = -1;          // 場面: 追う機体（-1: 旅の探査機）と、追い始める時刻
    double followFrom = 0;
};

// 置いた場所（ブラウザ版の HoldPlaced）: 基準天体・置きたい位置・最後に置けた位置（天体固定座標）
struct Placed {
    bool on = false;
    int ref = 0;
    V3 want, last;
};

struct App {
    std::vector<Body> B;
    Sky sky;
    int skyMode = 0;  // 0: 星のみ, 1: 星座線, 2: 星座線と名前
    AsteroidBelt belt;
    bool showClouds = true;     // 地球の低空の立体の雲（clouds.h）
    Placed placed;
    bool clearSkyOn = false;    // 空を見るために地上へ移った時（ClearSkyHere）、その場所のまわりの空を晴れにする
    V3 clearSky;                // その場所（地球と一緒に回る座標 km）
    bool showAsteroids = true;  // 小惑星帯などの粒（軌道表示 O が有効な時に表示）
    bool showMilkyWay = true;   // 天の川の光
    Ship ship;
    Cam cam;
    double tDays = 0;
    int timeIdx = 0;
    bool paused = false;
    int target = B_MOON;
    bool cockpit = false, showOrbits = true, showMoonMarkers = true, showHelp = false, invertY = false;
    bool shotMode = false;        // 画面を保存して終わる起動（--shot）。毎回同じ画面になるよう、細かい標高の窓をその場で組み立てる
    bool mouseCaptured = true;
    int pad = -1;                 // 使用中のゲームパッド番号（-1: なし）
    bool padTrigSeen[2] = {false, false};
    bool padZoom = false;
    bool eventZoom = false;       // 太陽面通過・惑星の接近へワープした後のズーム（右クリック・移動・ワープで解除）
    double eventZoomFov = 8;      // そのズームの視野 deg（ガリレオの木星の衛星の場面は 0.5°）
    // 自動操縦
    bool autopilot = false;
    bool apAutoEngine = false;
    int apPhase = 0;        // UI_AP_TURN 〜 UI_AP_AVOID
    double apRemain = 0;    // 到着点までの残り距離 km
    std::string toast;
    double toastTime = 0;
    // ワープ演出
    double warpT = -1;      // 演出開始からの実時間 秒（-1: 停止中）
    int warpTarget = 0;
    bool warpLand = false, warpJumped = false;
    double relU = 0, relUV = 0;           // 光速に近い見え方の強さ 0〜1（速さ / 光速を、時間をかけて追いかける）と、その変化の速さ /秒
    V3 relDir = {0, 0, -1};               // その見え方の進む向き（止まった後も、ほどけ終わるまで最後の向きを使う）
    bool testBrake = false;               // 確認用: ブレーキを押し続ける（--brake-at）
    bool warpBig = false;                 // 恒星間ワープ（遠く離れた所へ。演出を長く・大きく）
    double warpDist = 0;                  // ワープを始めた時の目標までの距離 km
    int warpBookmark = -1;                // ブックマークへのワープ中はその番号
    int nextBookmark = 0;                 // N キーで次に向かうブックマーク
    bool eventsOpen = false;              // 天文イベント一覧（K キー）
    bool mapOpen = false;                 // 全体図（F3 キー）
    int mapCenter = 0;                    // 全体図の中心の天体（0: 太陽、ほかは惑星など）
    double mapRange = 0;                  // 全体図の半径 km（0: 中心に合わせて自動）
    bool mapStars = false;                // 全体図: 太陽のまわりの恒星の図（太陽中心から縮小し切ると）
    bool mapWasCaptured = false;          // 全体図を開く前にマウスを捕捉していたか
    int timeSign = 1;                     // 天体の時刻の進む向き（1: 順、0: 止める、-1: 逆）。倍率の大きさは timeIdx
    bool showInfo = false;                // ターゲットの天体の情報（I キー）
    bool searchOpen = false;              // 天体の検索（/ キー）
    std::string searchText;               // 入力中の文字（UTF-8）
    int searchSel = 0, searchTab = 0;     // 選んでいる候補・分類のタブ
    double groundTz = 0;                  // 地上の都市の標準時（UTC からの時間）
    bool groundTzOk = false;              // 都市を選んでその近くにいる間だけ標準時で表示する
    int groundTzBody = -1;
    std::string groundTzName;             // "UTC+9" など
    V3 groundTzPlace;                     // その都市（天体固定座標）
    struct Meteor {                       // 流れ星: 放射点 rad から side の向きへ、角度 d から len だけ流れる
        V3 rad, side;
        float d = 0, len = 0, t = 0, dur = 1, bright = 1;
    };
    std::vector<Meteor> meteors;
    int resumeMode = 1;                   // 起動時に前回の続きから 0: しない, 1: 場所だけ, 2: 場所と日時
    int eventsPage = 0;                   // 0: 天文イベント, 1: 彗星・連星, 2: 探査機のできごと, 3: 歴史, 4: 探査機の旅, 5: アポロ計画, 6: アルテミス計画（Tab で切り替え）
    std::vector<AstroEvent> historyEvents;   // 歴史上の日食・月食（起動時に求める）
    std::vector<V3> sl9Dirs;                 // シューメーカー・レビー第 9 彗星の衝突痕の木星に固定した向き（起動時に求める）
    int locScars = -1, locScarCount = -1;   // シェーダの scars / scarInfo
    std::vector<AstroEvent> probeEvents;  // 探査機のできごと（起動時に軌跡から求める）
    std::vector<AstroEvent> cometEvents;  // 彗星の近日点と地球への最接近（起動時に求める）
    std::vector<AstroEvent> events;
    int eventSel = 0;
    int warpEvent = -1;                   // イベントへのワープ中はその番号
    int photoMode = 0;                    // 写真モード（Z キー）0: 通常, 1: 表示を隠す, 2: 表示と自機を隠す
    bool touchUI = false;                 // 指で操作する（画面のボタンとドラッグ。タッチを検出すると有効になる）
    Vector2 touchDrag = {0, 0};           // このフレームのドラッグ量（機首の向き）
    int touchHeld = -1;                   // 押し続けているボタン
    bool touchWasDown = false, touchMoved = false;
    Vector2 touchStart = {0, 0}, touchPrev = {0, 0};
    bool tapped = false;                  // このフレームで指を離した（動かさずに）
    Vector2 tapPos = {0, 0};
    int introPage = -1;                   // 初回の案内のページ（-1: 表示しない）
    bool physics = false;                 // 重力モード（R キー）: 天体の重力を受けて飛ぶ（オフ: 機首の向きへ進むアーケード式）
    bool frameLock = false;               // 基準系を自機に固定（Shift+F）: 近くの天体と一緒に動かず、太陽に対してその場にとどまる
    bool tourOn = false;                  // 自動ツアー（U キー）
    bool voyageOn = false;                // 探査機の旅
    int voyProbe = -1, voyCard = -1, voyLeg = 1;   // voyLeg: 区間（1 が最初の旅、2 以降が延長ミッション）
    int voyMain = -1;   // 探査機の旅の探査機（voyProbe は追っている機体。切り離した機体を追う場面ではその機体）
    std::vector<VoyageStep> voySteps;
    double voyCruise = 86400, voyRate = 1, voyLength = 0;
    int voySpeed = 1;                     // 旅の巡航の速さ（0: ゆっくり, 1: 標準, 2: 速い）
    bool voyDone = false, voySavedCockpit = false, voySavedPhysics = false;
    V3 voyAim = V3(0, 0, -1);
    int voyAimBody = -1;                  // カメラが追っている天体と、前のフレームでの見たい向き（滑らかに追うため）
    V3 voyAimPrevWant = V3(0, 0, -1);
    V3 voyUp = Y_UP, voyUpPrevWant = Y_UP;   // アポロ: 画面の上にする向き（滑らかにしたもの）と、前のフレームでの上にしたい向き
    double voyLaunchK = 1, voyLaunchMid = 0; // 打ち上げのロケット: カメラの離れ方の倍率と見る点 km（形が変わる時に滑らかに。LaunchCamK）
    double voyCamK = 1, voyCamMid = 0;       // アポロ: カメラの離れ方の倍率と、見る点の機体の底からの高さ km（形が変わる時に滑らかに）
    double voyGroundW = 0;                   // アポロ: 地面の近くの見方への移り具合（0: 上空の見方, 1: 地面から）
    double voyLowCam = 0;      // 月面の宇宙飛行士のそばまでカメラを下げる割合（0: ふつうの最低の高さ）
    V3 voyPush;                 // 旅: カメラを追う機体から遠ざける球の中心の、機体の位置からのずれ km（機体と離れていく部品の両方を見る間は、見ている点）
    double voyPullW = 0, voyPullDist = 0;    // 天体を短い周期で回る間に、天体から離れて軌道ごと見る見方への移り具合と、天体の中心からの距離 km
    V3 voyPullDir = Y_UP;                    // その時の天体からカメラへの向き（どれも VoyageOrbitPull を滑らかにしたもの）
    V3 voyPullN = Y_UP;                      // その時の軌道の面の法線（探査機のそばから見る向きと離れて見る向きの間を移す時に回す軸）
    V3 voyPullDPrev = Y_UP;                  // 前のフレームのカメラの向き（移る間に向きが速く回らないように）
    bool voyPullDPrevOk = false;
    double voyPullStepDt = 0;                // そのフレームの画面の秒（UpdateVoyage で入れる。頭出しの時は 0）
    double voyPullPhi = 0;                   // 移す時に回す角度（前のフレームから続ける）
    bool voyPullPhiOk = false;
    double voyRateFree = 0;                  // 下の離れて見る見方の移る間の抑え方を入れる前の時間の速さ（移り具合はこれで決める）
    V3 voyUpCam = Y_UP;                      // 前のフレームの、探査機のそばのカメラの画面の上（黄道の極の近くで速く回らないように）
    int voyPullBody = -1;
    std::vector<V3> voyTrack;             // 旅の全行程の太陽中心の位置（右上の小さな全体図に描く）
    std::vector<double> voyTrackT;
    std::vector<V3> voyStepPos;           // 各場面の太陽中心の位置
    bool voyMap = true;                   // 右上の小さな全体図を出す（F3 で切り替え）
    struct VoyLocal {                     // 天体の近くの拡大図に描く道（場面ごとに一度だけ求める）
        bool ready = false;
        double span = 0;                  // 場面の時刻の前後この日数の間は拡大図にする
        V3 center;                        // 図の中心: 場面の時刻の天体の位置（太陽から）
        bool follow = false;              // 天体から見た道（アポロ計画の月のまわり）。rel は各時刻の天体から、body は 0
        std::vector<V3> rel, body;        // 探査機と天体の位置（太陽から見た位置 − center。全体図と同じ、太陽に対して止まった見方）
        std::vector<double> t;
    };
    std::vector<VoyLocal> voyLocal;
    double voyLookYaw = 0, voyLookPitch = 0, voyLookHold = 0;   // 旅の途中で見回した角度と、自動の向きに戻るまでの秒
    std::string pendingVoyage, pendingScene;   // URL で指定された旅（起動の最後に始める）
    double pendingVoyageT = NAN;
    int pendingLeg = 1;
    std::vector<AstroEvent> voyageEvents;
    int apolloMission = -1;               // アポロ計画の飛行を追っている間は APOLLO_MISSIONS の番号（探査機の旅の仕組みで見せる）
    std::vector<V3> voyMoonTrack;         // その間の月の位置（地球中心。右上の全体図に描く）
    std::vector<AstroEvent> apolloEvents; // イベント一覧の「アポロ計画」のページ
    std::vector<AstroEvent> artemisEvents;   // イベント一覧の「アルテミス計画」のページ
    std::string pendingApollo;            // URL で指定されたアポロ（アルテミス）の飛行（APOLLO_MISSIONS の名前）
    int tourIdx = 0;
    double tourTime = 0;                  // 今の場面に着いてからの実時間 秒
    std::vector<AstroEvent> tourEvents;
    std::vector<int> tourStops;           // tourEvents の各場面の TOUR の番号
    bool settingsOpen = false;            // 設定画面（F10 キー）
    int settingsSel = 0;
    bool dateOpen = false;                // 日時指定（Y キー）
    std::string dateDigits;               // 入力中の数字（YYYYMMDDhhmm）
    double warpPhase = 0;   // 光の筋の流れ（強さに応じて進む）
    Mesh sphere{};
    std::vector<Mesh> ringMesh;           // 環（RingSets() と同じ並び）
    std::vector<Mesh> shapeMesh;          // 実際の形（g_shapes と同じ並び）
    Mesh shipPart[SP_COUNT]{};             // 自機の部品（own_ship.h）
    ShipPose shipPose = ShipPoseOf(0);     // 自機の今の形（エンジンを替えると約 1 秒で次の形へ）
    ShipPose shipPoseVel{};                // その動く速さ（1 秒あたり）
    bool shipPoseInit = false;
    Vector3 flameCol = {1, 1, 1};          // 炎の色（0..1）
    Mesh probeMesh[PM_COUNT]{};
    float probeOuter[PM_COUNT]{};          // 機体の形の大きさ（原点から最も遠い頂点まで）km
    Material shipMat{};
    Shader shipShader{};
    int locSunDir = -1, locSunColor = -1, locFillDir = -1, locFillColor = -1, locEngColor = -1, locEngGlow = -1, locNavBlink = -1, locPartGlow = -1;
    Material mat{};
    Shader shader{};
    Texture2D earthColor{}, earthData{};  // 地球の実データ（読めなければ手続き生成で描く）
    Texture2D polarTex[4]{};   // 月と火星の極の細かい標高（g_polar。texture6）
    Texture2D detailTex[6]{};  // 地球・月・火星の細かい標高と、その地域だけのもっと細かい標高のカメラの周りの窓（g_detail）
    Texture2D earthMonths{}, earthClouds{};  // 地球の 12 か月の地表の色（A は海氷）と雲（読めなければ 4 月の色と手続きの雲）
    bool earthTex = false;
    Texture2D moonColor{}, moonData{};    // 月の実データ
    Texture2D moonRock{}, marsTi{};       // 地表の素材: 月の岩の多さ、火星の熱慣性と砂丘地帯（tools/make_surface_props.py）
    bool moonTex = false;
    Texture2D milkyWay{};                 // 天の川の光（赤道座標の全天画像）
    std::vector<Texture2D> deepSkyTex;    // 星雲・銀河・星団の絵（DEEP_SKY の順）
    std::vector<Texture2D> ringTex;       // 環の半径方向の不透明度（RingSets() と同じ並び）
    int locRingInfo = -1;
    Shader beltShader{};                  // 小惑星などの粒を GPU で計算して描く
    Shader miniShader{};                  // 地表の近くの球のミニマップ
    int locMiniCenter = -1, locMiniTint = -1, locMiniData = -1, locMiniMonths = -1, locMiniSun = -1;
    unsigned int beltVao = 0, beltVbo = 0;
    int beltCount = 0;
    struct BodyMap { std::string name; int kind = 0; bool height = false, wide = false, liquid = false; float mean = 0.5f; Texture2D color{}, mask{}, data{}; };
    std::vector<BodyMap> maps;            // 探査機の画像による地図（assets/maps.bin）
    int locMapInfo = -1, locMapInfo2 = -1, locMapLatK = -1, locOppB0 = -1, locEarthLit = -1;
    Shader skyShader{};                   // 大気の中から見た空
    int locSkyUp = -1, locSkySun = -1, locSkyBeta = -1, locSkyMie = -1, locSkyOzone = -1, locSkyDensity = -1, locSkySunVis = -1, locSkyDust = -1;
    Shader zodiShader{}, airglowShader{};  // 黄道光と大気光（skyglow.h）
    Texture2D zodiTex{};
    float faintSky = 0;                   // 空の淡い光（黄道光・大気光・オーロラ・地球照）が見える割合（UpdateFaintSky）
    Shader limbShader{};                  // 宇宙から見た地球の縁の空気の層（limbair.h）
    Mesh limbMesh{};
    int locLimb[6]{};
    int locZodi[8]{}, locAirglow[6]{};
    Shader auroraShader{};               // オーロラ（aurora.h）
    Texture2D auroraTex{};
    int locAurora[8]{};
    Shader nlcShader{};                  // 夜光雲（nlc.h）
    int locNlc[11]{};
    Shader giantAuroraShader{};          // 木星と土星のオーロラ（giant_aurora.h）
    Texture2D giantAuroraTex[2]{};
    int locGiantAurora[9]{};
    int locFrost = -1, locMiniFrost = -1;   // 火星の季節の霜（marsfrost.h）
    Shader plumeShader{};                 // イオの噴煙（plumes.h）
    int locPlume[8] = {};
    Shader entryShader{};                 // 大気圏突入の光（reentry.h）
    int locEntry[10] = {};
    Material geyserMat{};                 // エンケラドゥスの噴水（plumes.h）と、画面に張る格子
    Mesh geyserGrid{};
    int locGeyser[11] = {};
    int quality = 2;                      // 画質 0: 低, 1: 中, 2: 高
    float autoRes = 1;                    // ブラウザ版: 描くのが重い時に 3D の解像度に掛ける倍率（UpdateAutoRes）
    float exposure = 1;                   // 明るさの自動調整の倍率（UpdateExposure）
    int locCloudVol = -1, locCloudClear = -1, locCloudImg = -1, locExposure = -1, locShipExposure = -1;
    RenderTexture2D lowRes{};             // 画質「低」で 3D を描く縮小バッファ
    int locRelBeta = -1, locRelDir = -1, locSunInfo = -1;
    int locLight = -1, locLightObj = -1, locC1 = -1, locC2 = -1, locAtm = -1, locParams = -1, locDetail = -1;
    int locOcc = -1, locOccN = -1, locSunAng = -1;
    int locAtmBeta = -1, locAtmMie = -1, locAtmOzone = -1, locAtmHaze = -1, locCamUp = -1, locAtmExt = -1, locAtmAlb = -1, locAtmDust = -1;
    int locThruAir = -1, locThruExt = -1, locThruBeta = -1, locThruMie = -1, locThruOzone = -1, locThruNight = -1, locThruDust = -1;
    int locHazeAir = -1, locHazeSky = -1, locHazeBeta = -1, locHazeClear = -1;
    Mesh terrainMesh{};                   // 地表近くの地形の格子（頂点は (u, φ)。形はシェーダで作る）
    int locTerrA = -1, locTerrB = -1, locTerrC = -1, locTerrD = -1, locTerrRing = -1, locTerrStep = -1;
    int locClipA = -1, locClipP = -1, locClipU = -1, locClipV = -1;
    int locDetA = -1, locDetB = -1, locDetC = -1, locDetD = -1, locDetE = -1, locDetF = -1, locTerrE = -1;
    int locNearOn = -1, locNearI = -1, locNearF = -1, locNearSite = -1;
    std::vector<Vector3> dust;
    double glow = 0;
    double camYaw = NAN, camPitch = 0, camDist = 60;
};

static const double TIME_SCALES[] = {1, 10, 60, 600, 3600, 86400, 864000, 8640000, 31557600};
static const char* TIME_SCALE_NAMES[] = {"x1", "x10", "x60 (1min/s)", "x600 (10min/s)", "x3600 (1h/s)",
                                         "x86400 (1d/s)", "x864000 (10d/s)", "x8.64M (100d/s)", "x31.6M (1y/s)"};
static const int TIME_SCALE_COUNT = sizeof(TIME_SCALES) / sizeof(TIME_SCALES[0]);

// 時間の倍率の段: x1 が 1、x0（天体の時刻を止める）が 0、逆に進める -x1 が -1、…
static int TimeLevel(const App& app) { return app.timeSign == 0 ? 0 : app.timeSign * (app.timeIdx + 1); }
static void SetTimeLevel(App& app, int level) {
    level = std::max(-TIME_SCALE_COUNT, std::min(TIME_SCALE_COUNT, level));
    app.timeSign = level > 0 ? 1 : level < 0 ? -1 : 0;
    app.timeIdx = level == 0 ? 0 : std::abs(level) - 1;
}
// 自機の加速・移動の倍率: 逆に進める時も同じ大きさ、x0 では x1
static double ShipTimeScale(const App& app) { return app.timeSign == 0 ? 1.0 : TIME_SCALES[app.timeIdx]; }
static std::string TimeScaleName(const App& app) {
    return app.timeSign == 0 ? "x0" : std::string(app.timeSign < 0 ? "-" : "") + TIME_SCALE_NAMES[app.timeIdx];
}

static V3 ShipWorld(const App& app) { return app.B[app.ship.ref].pos + app.ship.local; }
static void SetShipWorld(App& app, V3 w) { app.ship.local = w - app.B[app.ship.ref].pos; }
static void Toast(App& app, const std::string& s) { app.toast = s; app.toastTime = 2.5; }

// 地表で方位・地平線を測る天体: 基準の天体。ただし地表に降りた探査機（SLIM・チャンドラヤーン 3 号など）が基準の時は、
// その探査機が立つ天体（基準は探査機のまま。地形を読んで探査機が置き直されても、自機が一緒に動くように）
static int SurfaceFrameBody(const App& app) {
    const Body& r = app.B[app.ship.ref];
    if (r.d.kind != KIND_PROBE) return app.ship.ref;
    for (size_t g = 1; g < app.B.size(); g++) {
        const Body& b = app.B[g];
        if (b.active && b.d.kind != KIND_PROBE && b.d.kind != KIND_GAS && b.d.kind != KIND_STAR && SurfaceDist(b, r.pos) < 1)
            return (int)g;
    }
    return app.ship.ref;
}

// 基準系の再判定: 影響圏に入っている最も小さい天体を基準にする
static void UpdateReferenceFrame(App& app) {
    V3 w = ShipWorld(app);
    int best = B_SUN;
    double bestSoi = 1e301;
    // 地表近く（高度 100 km 以下）にいる時は、上空を通る人工衛星や探査機に乗り移らない（地上で時間を進めた時など）
    if (app.frameLock) {
        if (app.ship.ref == B_SUN) return;
        app.frameLock = false;   // ワープ・地上へ移る・イベントなどで天体のそばに置かれたら固定をやめる
    }
    const Body& cur = app.B[app.ship.ref];
    bool onGround = cur.d.kind != KIND_PROBE && SurfaceDist(cur, w) < 100;
    // 範囲の同じもの（探査機・人工衛星はどれも 2000 km）は一番近いものに（ハッブルにワープした時、2000 km 以内を通る ISS に
    // 乗り移り、ハッブルが流れていくことがあった）
    double bestDist = 1e301;
    for (size_t i = 1; i < app.B.size(); i++) {
        const Body& b = app.B[i];
        if (!b.active || (onGround && b.d.kind == KIND_PROBE)) continue;
        double d = Len(w - b.pos);
        if (d < b.soi && (b.soi < bestSoi || (b.soi == bestSoi && d < bestDist))) { best = (int)i; bestSoi = b.soi; bestDist = d; }
    }
    if (best != app.ship.ref) {
        app.ship.ref = best;
        SetShipWorld(app, w);
    }
}

static void WarpTo(App& app, int ti, bool land) {
    const Body& b = app.B[ti];
    double from = Len(b.pos - ShipWorld(app));
    // 照らしている恒星の側（昼側）から見る。恒星は太陽の側から
    int host = HostStar(app.B, ti);
    V3 toSun = ti == B_SUN ? Norm(app.B[B_EARTH].pos) : host == ti ? Norm(-b.pos) : Norm(app.B[host].pos - b.pos);
    V3 side = Cross(toSun, Y_UP);
    if (Len(side) < 1e-6) side = V3(1, 0, 0);
    side = Norm(side);
    V3 dir = Norm(toSun * 0.6 + side * 0.8 + Y_UP * 0.15);
    app.ship.ref = ti;
    app.ship.speed = 0;
    app.autopilot = false;
    // 地表にある機体（着地したホイヘンス・NEAR シューメーカーなど）: 地面にもぐらないよう、斜め上から見下ろす
    const Body* ground = nullptr;
    V3 gUp, gSide;
    if (!land && b.d.kind == KIND_PROBE)
        for (const Body& g : app.B)
            if (&g != &b && g.d.kind == KIND_ROCKY && SurfaceDist(g, b.pos) < 1) {
                V3 up = Norm(b.pos - g.pos), h = dir - up * Dot(dir, up);
                ground = &g;
                gUp = up;
                gSide = Len(h) > 1e-9 ? Norm(h) : Norm(Cross(up, Y_UP));
                dir = Norm(gSide * 0.6 + up * 0.8);
            }
    if (!land && b.d.kind == KIND_PROBE) {
        // 探査機・人工衛星: 小さいので、ズームした視野（8°）で機体が視野の 6 割ほどに映る距離から見る（右クリック・加速で
        // 元の視野へ）。カメラは自機の少し上・後ろ（後ろから見る視点は上 13 m・後ろ 55 m、操縦席は上 2.5 m）にあるので、
        // その分だけ自機を下げて近づけ、探査機が画面の中央に来るようにする
        double camDist = std::max(b.outer / std::tan(2.4 * DEG), 0.09);   // 数 m の小さな探査機も、カメラから 90 m 以上
        auto place = [&](V3 d) {
            app.ship.q = QuatFromBasis(-d, Y_UP);
            app.ship.local = d * std::max(b.outer * 1.5, camDist - (app.cockpit ? 0.0 : 0.055)) -
                             ShipUp(app.ship) * (app.cockpit ? 0.0025 : 0.013);
        };
        place(dir);
        // 地表の機体: 自機かカメラが地面の最低高度より下だと、毎フレームの地面との当たりで押し上げられ、機体が画面の中央から
        // ずれる（でこぼこのエロスでは自転の向き次第で 2.5° を超えた）。当たらない向きまで見下ろす角度を 2° ずつ上げる
        if (ground) {
            auto clear = [&](V3 p, double minAlt) {
                V3 rel = p - ground->pos;
                double d = Len(rel);
                return d > 0 && d >= SurfaceRadius(*ground, rel * (1.0 / d)) + minAlt;
            };
            double margin = 0.002, el0 = std::asin(0.8);
            for (int k = 1; k <= 19; k++) {
                if (clear(b.pos + app.ship.local, MinAltitude(*ground) + margin) &&
                    clear(b.pos + dir * camDist, MinAltitude(*ground) * 0.5 + margin))
                    break;
                double el = std::min(90 * DEG, el0 + 2 * DEG * k);
                dir = Norm(gSide * std::cos(el) + gUp * std::sin(el));
                place(dir);
            }
        }
        app.eventZoom = true;
        app.eventZoomFov = b.d.heli ? 1.6 : b.d.luno ? 4 : b.d.philae ? 2.5 : b.d.h2cap ? 1.0 : 8;   // インジェニュイティは 1.2 m と小さいので、もっと拡大する
    } else if (!land) {
        // 探査機と同じく、カメラが自機の上にある分だけ自機を下げて、天体が画面の中央に来るようにする（下げないと、小さな
        // 天体ほど中央から下にずれた。ディモルフォスで 2.1°、アポフィスで 1.0°）
        double d = std::max(b.d.radius * 4.0, b.outer * 2.4);
        app.ship.q = QuatFromBasis(-dir, Y_UP);
        app.ship.local = dir * d - ShipUp(app.ship) * (app.cockpit ? 0.0025 : 0.013);
    } else {
        dir = Norm(toSun * 0.85 + side * 0.5);
        double r = SurfaceRadius(b, dir) + MinAltitude(b) + 0.15;
        app.ship.local = dir * r;
        V3 east = Cross(b.pole, dir);
        if (Len(east) < 1e-6) east = side;
        // 東向き・やや下向き（地平線が画面中央より少し上に来る）
        V3 fwd = Norm(Norm(east) - dir * 0.08);
        app.ship.q = QuatFromBasis(fwd, dir);
    }
    UpdateReferenceFrame(app);
    if (app.warpBig) Toast(app, std::string(T(UI_WARP_STAR)) + ": " + TR(b.d.jp, b.d.en) + "  (" + FmtDist(from) + ")");
    else Toast(app, std::string(land ? T(UI_LAND) : T(UI_WARP)) + ": " + TR(b.d.jp, b.d.en));
}

// 日食・超新星・都市の夜空などを見に地球の地上へ移ったら、見どころが雲に隠れないよう、その場所のまわりを晴れにする（clouds.h）
static void ClearSkyHere(App& app) {
    const Body& b = app.B[B_EARTH];
    app.clearSkyOn = app.ship.ref == B_EARTH && SurfaceDist(b, ShipWorld(app)) < 0.5;
    if (!app.clearSkyOn) return;
    double cs = std::cos(b.spin), sn = std::sin(b.spin);
    const V3& l = app.ship.local;
    app.clearSky = V3(Dot(l, b.ex * cs - b.ez * sn), Dot(l, b.pole), Dot(l, b.ex * sn + b.ez * cs));
}

// 天体の緯度（地図の緯度。MapLatScale）・経度（東経が正）・高度に置き、北の地平線のやや手前を見下ろす
static void PlaceAt(App& app, int ti, double lat, double lon, double altKm) {
    const Body& b = app.B[ti];
    double cs = std::cos(b.spin), sn = std::sin(b.spin);
    V3 X = b.ex * cs - b.ez * sn, Z = b.ex * sn + b.ez * cs;  // 本体座標の X 軸（経度 0）と Z 軸
    V3 o = MapLatLonDir(b.d, lat, lon);
    V3 dir = X * o.x + b.pole * o.y + Z * o.z;
    app.ship.ref = ti;
    app.ship.speed = 0;
    double r0 = SurfaceRadius(b, dir), alt = std::max(altKm, MinAltitude(b));
    app.ship.local = dir * (r0 + alt);
    V3 north = b.pole - dir * Dot(b.pole, dir);
    if (Len(north) < 1e-9) north = X;
    north = Norm(north);
    double dip = std::acos(r0 / (r0 + alt)) + 12 * DEG;  // 地平線の見下ろし角 + 12°
    V3 fwd = north * std::cos(dip) - dir * std::sin(dip);
    app.ship.q = QuatFromBasis(fwd, north * std::sin(dip) + dir * std::cos(dip));
    UpdateReferenceFrame(app);
    ClearSkyHere(app);
}
