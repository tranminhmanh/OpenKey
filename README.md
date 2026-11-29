# OpenKey (Bản nâng cấp — macOS & Windows)

[![GitHub release](https://img.shields.io/github/v/release/tranminhmanh/OpenKey.svg)](https://github.com/tranminhmanh/OpenKey/releases/latest)
[![macOS Build](https://github.com/tranminhmanh/OpenKey/actions/workflows/macos-build.yml/badge.svg)](https://github.com/tranminhmanh/OpenKey/actions/workflows/macos-build.yml)
[![Engine Unit Tests](https://github.com/tranminhmanh/OpenKey/actions/workflows/engine-tests.yml/badge.svg)](https://github.com/tranminhmanh/OpenKey/actions/workflows/engine-tests.yml)
[![MSBuild](https://github.com/tranminhmanh/OpenKey/actions/workflows/msbuild.yml/badge.svg)](https://github.com/tranminhmanh/OpenKey/actions/workflows/msbuild.yml)

Bản fork duy trì & nâng cấp từ [tuyenvm/OpenKey](https://github.com/tuyenvm/OpenKey) (giấy phép GPL), tập trung vào **độ ổn định trên macOS/Windows hiện đại**, sửa các lỗi tồn đọng lâu năm (đơ phím, đúp chữ Spotlight, mất phím tắt sau khi mở khóa màn hình), bổ sung **danh sách loại trừ ứng dụng**, hỗ trợ phím **Fn (🌐 Globe)**, **Simple Telex 2**, và thiết lập **Unit Test + CI/CD đa nền tảng**.

👉 **[Tải bản mới nhất (macOS Universal & Windows x64/x86)](https://github.com/tranminhmanh/OpenKey/releases/latest)**

---

## So sánh bản nâng cấp với bản gốc (`tuyenvm/OpenKey`)

| Hạng mục | Bản gốc (`tuyenvm/OpenKey`) | Bản nâng cấp (`tranminhmanh/OpenKey`) |
|---|---|---|
| **Ổn định `CGEventTap` (macOS)** | Khi macOS timeout hoặc máy tải cao, EventTap bị tắt im lặng và ngừng gõ tiếng Việt cho tới khi mở lại app. | Tự động bật lại khi gặp `kCGEventTapDisabledByTimeout` / `UserInput`, có **watchdog mỗi 5 giây**, tự phục hồi sau Sleep/Wake và bật `NSActivityLatencyCritical` chống App Nap. |
| **Apple Mail & Chrome Remote Desktop (macOS)** | Dễ đơ phím hoặc làm Chrome Remote Desktop nhận nhầm phím gõ tiếng Việt là thao tác bàn phím cục bộ. | Chuyển sang `kCGAnnotatedSessionEventTap` (có fallback) và gửi event qua `PostTapEvent` giữ nguyên target PID/PSN. |
| **Lỗi lag & đúp chữ Spotlight (macOS)** | Gọi đồng bộ `CGWindowListCopyWindowInfo` 2 lần mỗi phím bấm và nhận nhầm cửa sổ Spotlight đã đóng (`alpha == 0`) gây đúp ký tự. | Kiểm tra `alpha > 0` và `layer > 0` kèm **cache TTL 250ms** (tự xóa cache khi đổi app/nhấn Esc, Enter, `Cmd+Space`). |
| **Chế độ `vOtherLanguage` & an toàn bộ nhớ (macOS)** | Gọi `TISCopyCurrentKeyboardInputSource()` mỗi phím, rò rỉ `isource`, over-release `langRef`, thiếu kiểm tra `NULL` và `_syncKey.empty()`. | Lắng nghe sự kiện hệ thống `kTISNotifySelectedKeyboardInputSourceChanged` (0 IPC mỗi phím), sửa toàn bộ lỗi quản lý bộ nhớ CoreFoundation và guard `_syncKey`. |
| **API macOS & cấu hình Xcode** | Dùng API cũ đã deprecated (`SMLoginItemSetEnabled`, `launchApplicationAtURL:`, `NSKeyDownMask`, `NSCriticalAlertStyle`), lệch deployment target `10.10`/`10.14`. | Nâng cấp lên **`SMAppService`** (macOS 13+, giữ fallback 11–12), **`openApplicationAtURL:configuration:completionHandler:`**, đồng bộ **macOS 11.0+**, build **Universal (`arm64` + `x86_64`)** sạch **0 warning**. |
| **Phím Fn (🌐 Globe) trên macOS** | Chưa hỗ trợ. | Hỗ trợ chọn phím **🌐 (Fn/Globe)** làm phím tắt chuyển ngôn ngữ ngay trong Bảng điều khiển. |
| **Danh sách loại trừ ứng dụng (macOS & Windows)** | Chỉ tự ghi nhớ thụ động qua SmartSwitchKey, không có giao diện quản lý danh sách loại trừ. | Có cửa sổ **Danh sách ứng dụng loại trừ** trên cả **macOS** (menu thanh trạng thái) và **Windows** (Bảng điều khiển + khay hệ thống), cài sẵn mặc định tắt tiếng Việt cho Terminal, iTerm2, Warp, Ghostty, VS Code, Cursor, Xcode, Zed, Claude Desktop, CMD, PowerShell, Windows Terminal. |
| **Mất phím tắt sau khi mở khóa màn hình (Windows)** | Sau khi Lock/Unlock hoặc Sleep/Wake, trạng thái modifier bị kẹt khiến phím tắt chuyển Anh/Việt không hoạt động. | Lắng nghe `WM_WTSSESSION_CHANGE` & `WM_POWERBROADCAST`, tự cài lại hook bàn phím/chuột và đồng bộ lại trạng thái modifier từ hệ điều hành. |
| **Kiểu gõ Simple Telex 2 & tương thích Win 10 (Windows)** | Thiếu Simple Telex 2 trên UI/tray; gọi thẳng `GetTempPath2` (có thể lỗi trên Win 10 cũ). | Bổ sung **Simple Telex 2**, tự động nạp động `GetTempPath2W` có fallback về `GetTempPathW`, dùng `PROCESS_QUERY_LIMITED_INFORMATION` để nhận diện chính xác cửa sổ chạy quyền Admin. |
| **Kiểm thử tự động & CI/CD** | Chưa có Unit Test cho lõi C++ Engine; CI chỉ build Windows. | Có **24 Unit Test C++** cho lõi `engine/` (Telex, VNI, Simple Telex 1/2, Macro, SmartSwitchKey, ConvertTool) chạy tự động trên **Ubuntu, macOS, Windows** + CI build **macOS Universal** & **Windows x64/x86**. |
| **Cập nhật tự động (Auto-update)** | Trỏ về `tuyenvm/OpenKey` và `version.json` bị lệch phiên bản. | Trỏ về `tranminhmanh/OpenKey` và đồng bộ phiên bản giữa `version.json`, Xcode và Windows resource. |

---

## Tính năng cốt lõi

- **Kiểu gõ:** Telex, VNI, Simple Telex 1, Simple Telex 2.
- **Bảng mã:** Unicode (dựng sẵn), TCVN3 (ABC), VNI Windows, Unicode tổ hợp, Vietnamese Locale CP 1258.
- **Hỗ trợ gõ tiếng Việt thông minh:**
  - Đặt dấu kiểu mới (`oà`, `uý`) hoặc kiểu cũ (`òa`, `úy`).
  - Kiểm tra chính tả, tự khôi phục từ tiếng Anh/từ sai chính tả, tạm tắt kiểm tra chính tả (`Ctrl`) hoặc tạm tắt OpenKey (`Cmd`/`Alt`).
  - Gõ tắt (Macro) không giới hạn độ dài, tự viết hoa theo từ gõ tắt (`btw` / `Btw` / `BTW`), hỗ trợ nhập/xuất file.
  - Quick Telex (`cc=ch`, `gg=gi`, `kk=kh`, `nn=ng`, `qq=qu`, `pp=ph`, `tt=th`), gõ tắt phụ âm đầu/cuối.
  - Tự chuyển chế độ & ghi nhớ bảng mã theo từng ứng dụng (**SmartSwitchKey**) kết hợp **Danh sách ứng dụng loại trừ**.
  - Công cụ chuyển mã văn bản nhanh qua clipboard.

---

## Cài đặt

> **Lưu ý:** Tắt các bộ gõ tiếng Việt khác (EVKey, UniKey, bộ gõ mặc định của macOS...) trước khi dùng OpenKey để tránh xung đột.

### macOS (Apple Silicon `arm64` & Intel `x86_64` — macOS 11.0+)

1. Tải `OpenKey<version>-macOS-Universal.zip` tại trang [Releases](https://github.com/tranminhmanh/OpenKey/releases/latest).
2. Giải nén và kéo `OpenKey.app` vào thư mục `/Applications`.
3. Vì bản build này được ký **ad-hoc** (chưa công chứng Apple Developer ID), chạy lệnh sau trong Terminal để gỡ cờ quarantine:
   ```bash
   xattr -cr /Applications/OpenKey.app
   ```
4. Mở `OpenKey.app` và cấp quyền **Accessibility (Trợ năng)** trong *System Settings → Privacy & Security → Accessibility*.
5. *(Tùy chọn)* Để dùng phím **Fn (🌐 Globe)** làm phím chuyển ngôn ngữ: vào *System Settings → Keyboard → Press 🌐 key to* chọn **Do Nothing (Không làm gì cả)**, sau đó tick ô **🌐** trong Bảng điều khiển OpenKey.

### Windows (`x64` & `x86`)

1. Tải `OpenKey<version>-Windows.zip` tại trang [Releases](https://github.com/tranminhmanh/OpenKey/releases/latest).
2. Giải nén vào thư mục bất kỳ và chạy `OpenKey64.exe` (hoặc `OpenKey32.exe` cho máy 32-bit).
3. Nếu cần gõ tiếng Việt trong các ứng dụng chạy quyền Administrator (như CMD/PowerShell Admin), bật tùy chọn **Chạy với quyền Admin** trong tab *Hệ thống*.

---

## Tự build & chạy Unit Test từ mã nguồn

### Chạy bộ Unit Test cho C++ Engine (Linux / macOS / Windows)

```bash
cmake -S tests/engine -B build/engine-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/engine-tests --config Release
ctest --test-dir build/engine-tests -C Release --output-on-failure --verbose
```

### Build macOS Universal (`arm64` + `x86_64`)

```bash
xcodebuild \
  -project Sources/OpenKey/macOS/OpenKey.xcodeproj \
  -scheme OpenKey \
  -configuration Release \
  -derivedDataPath build/macos \
  ARCHS="arm64 x86_64" \
  ONLY_ACTIVE_ARCH=NO \
  CODE_SIGN_IDENTITY="" \
  CODE_SIGN_STYLE=Manual \
  DEVELOPMENT_TEAM="" \
  CODE_SIGNING_REQUIRED=NO \
  CODE_SIGNING_ALLOWED=NO \
  build
```

### Build Windows (Visual Studio / MSBuild)

Mở `Sources/OpenKey/win32/OpenKey/OpenKey.sln` bằng Visual Studio 2022 (`v143`) và build cấu hình `Release` (`x64` / `x86`).

---

## Nguồn gốc & Giấy phép

- Dự án này là bản fork phát triển tiếp từ **[OpenKey](https://github.com/tuyenvm/OpenKey)** của tác giả **Mai Vũ Tuyên** (`maivutuyen.91@gmail.com`).
- Mã nguồn được phát hành mở dưới giấy phép **GNU General Public License (GPL)**. Mọi bản phân phối lại hoặc cải tiến từ dự án này cần tuân thủ giấy phép GPL và ghi nhận dự án gốc OpenKey.
