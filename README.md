# Encore-Lite-WhoscallFix

搭配 [Encore-Lite](https://github.com/px86-dev/Encore-Lite) 使用的非官方修正套件，修正 Whoscall（需 iOS 18 以上的版本）在 iOS 16 越獄裝置上啟動閃退的問題。

非官方專案，與 Whoscall、Encore Lite 無關。本專案不提供 Whoscall 的安裝檔。

## 原因

Whoscall 啟動時會查詢「即時來電辨識」（Live Caller ID Lookup）的狀態，用的是 iOS 18 才有的 `IdentityLookup.LiveCallerIDLookupManager`。iOS 16 沒有這些函式，Encore Lite 0.6.0 也沒有提供，呼叫時就跳到位址 0。

## 做法

載入時依符號名稱找出主程式裡空的匯入位置，補上一組小型實作，一律回報「未啟用」。不寫死位址、不掛鉤函式，也不連結 Substrate 或 ElleKit。系統或 Encore Lite 已經提供時不會更動。

即時來電辨識本身需要 iOS 18，本套件不會讓它在 iOS 16 上運作。

## 測試狀況

| 項目 | 狀態 |
| --- | --- |
| Whoscall 4.52.0（1888）主程式，ARM64 模擬器 | 已重現閃退，補上後該段程式碼可跑完 |
| Whoscall 4.52.0、iPhone 12、iOS 16.6.1、Dopamine（rootless） | 1.0.0 已確認可啟動 |
| iOS 16 其他版本、其他 Whoscall 版本 | 尚未實測 |
| RootHide、rootful、TrollFools | 可編譯，尚未實機測試 |
| iOS 15、iOS 17 以上 | 非修正對象 |

## 安裝

1. 安裝 Encore Lite，並讓它處理 Whoscall。
2. 到本頁的 Releases 依環境下載**其中一個**檔案：

   | 檔案 | 適用環境 | 安裝方式 |
   | --- | --- | --- |
   | `_rootless.deb` | Dopamine、palera1n rootless | Sileo 或 Filza |
   | `_roothide.deb` | RootHide | Sileo 或 Filza |
   | `_rootful.deb` | palera1n rootful | Sileo 或 Filza |
   | `_TrollFools.dylib` | TrollFools | 在 TrollFools 選 Whoscall 後注入 |

3. 完全關閉 Whoscall 後重新開啟。

## 紀錄

每次啟動會寫入 Whoscall 資料目錄中的 `Library/WhoscallFix.log`，前一次的保留在 `WhoscallFix-prev.log`。`still missing:` 是主程式裡其餘仍為空的符號，不一定會被呼叫；仍有閃退時可用來對照。

## 編譯

**用 GitHub**：Fork 本專案，到 Actions → Build → Run workflow，完成後會自動發布到 Releases。

**在自己的電腦**：需要 [RootHide 版 Theos](https://github.com/roothide/theos)（同時支援 rootless 與 rootful）和 iOS 16.5 SDK：

```
export THEOS=/path/to/theos
./build.sh
```

四種檔案會輸出到 `dist/`。只編其中一種：

```
make package FINALPACKAGE=1                                  # rootless
make package FINALPACKAGE=1 THEOS_PACKAGE_SCHEME=roothide    # RootHide
make package FINALPACKAGE=1 THEOS_PACKAGE_SCHEME=            # rootful
```

更新版本時只要改 `control` 的 `Version`。

## 回報問題

請附上 Whoscall、iOS、Encore Lite 的版本，以及 `Library/WhoscallFix.log`。`.ips` 可能含有識別碼，公開前請先檢查並遮蔽。

---

## English

Fixes the launch crash of Whoscall (versions that require iOS 18) on jailbroken iOS 16 with Encore Lite. Unofficial. No Whoscall binaries are provided.

At launch Whoscall asks `IdentityLookup.LiveCallerIDLookupManager` (iOS 18) for its extension's status. iOS 16 lacks it and Encore Lite 0.6.0 leaves the imports NULL. WhoscallFix fills those import slots, found by symbol name, with small implementations that report "disabled". It hooks nothing and links neither Substrate nor ElleKit. Live Caller ID Lookup itself still needs iOS 18.

Version 1.0.0 was confirmed to launch Whoscall 4.52.0 on an iPhone 12, iOS 16.6.1, Dopamine rootless. The other package formats build but have not been tested on a device. Releases contain rootless, RootHide and rootful packages plus a dylib for TrollFools; install only one. Run `./build.sh` with [roothide/theos](https://github.com/roothide/theos) to build them all. `.ips` files may contain identifiers; check them before posting.

## License

MIT
