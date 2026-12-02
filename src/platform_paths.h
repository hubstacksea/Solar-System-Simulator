// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
// OS ごとの保存先フォルダと表示言語
#pragma once
#include <string>

// スクリーンショットの保存先（ピクチャフォルダ内の SolarSystemVoyager）。末尾に区切り文字付き。
// 作れなければ空文字（カレントフォルダに保存する）
std::string ScreenshotDir();

// OS の表示言語が日本語か。環境変数 LC_ALL → LC_MESSAGES → LANG の最初に値があるものが ja で始まるか。
// どれも無ければ Windows は表示言語、macOS は「言語と地域」の優先言語の先頭（Linux は日本語でないとする）
bool OsPrefersJapanese();
