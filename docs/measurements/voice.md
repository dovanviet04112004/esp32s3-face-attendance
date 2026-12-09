# Giọng đọc tên trên kiosk

Số đo của KẾ HOẠCH §7.8: một clip tên sinh bằng giọng của §6.2.8 dài bao nhiêu, nặng bao nhiêu, mất
bao lâu, và bộ nghe lại có nghe ra đúng tên không.

## Mục lục

- [1. Clip tên đầu tiên, 09/12](#1-clip-tên-đầu-tiên-0912)
  - [1.1 Cách đo](#11-cách-đo)
  - [1.2 Kết quả](#12-kết-quả)
- [2. Zipformer 30M nghe lại cùng 18 bản, 09/12](#2-zipformer-30m-nghe-lại-cùng-18-bản-0912)
  - [2.1 Cách đo](#21-cách-đo)
  - [2.2 Kết quả](#22-kết-quả)
- [3. Take `hello` của hai thứ tiếng, 09/12](#3-take-hello-của-hai-thứ-tiếng-0912)
  - [3.1 Cách đo](#31-cách-đo)
  - [3.2 Kết quả](#32-kết-quả)
- [4. Image `voice/` và hai clip `hello` đã commit, 09/12](#4-image-voice-và-hai-clip-hello-đã-commit-0912)
  - [4.1 Cách đo](#41-cách-đo)
  - [4.2 Kết quả](#42-kết-quả)
- [5. Lượt đồng bộ đầu tiên làm watchdog nổ, 09/12](#5-lượt-đồng-bộ-đầu-tiên-làm-watchdog-nổ-0912)
  - [5.1 Chuyện gì xảy ra](#51-chuyện-gì-xảy-ra)
  - [5.2 Sau khi sửa](#52-sau-khi-sửa)
- [6. `hello` có dấu phẩy và chỗ nối ngắn lại, 09/12](#6-hello-có-dấu-phẩy-và-chỗ-nối-ngắn-lại-0912)
  - [6.1 Cách đo](#61-cách-đo)
  - [6.2 Kết quả](#62-kết-quả)
  - [6.3 Nghe trên kiosk](#63-nghe-trên-kiosk)
- [7. Câu `added` trước tên lúc thêm người, 09/12](#7-câu-added-trước-tên-lúc-thêm-người-0912)
  - [7.1 Cách đo](#71-cách-đo)
  - [7.2 Kết quả](#72-kết-quả)

## 1. Clip tên đầu tiên, 09/12

### 1.1 Cách đo

Thăm dò một lần ở scratchpad, không có target. Model `kjanh/KhanhTTS-OmniVoice@20d056b8` của
`gen_voice.py`, fp16 trên RTX 3050 Laptop 4 GB. Giọng là bản nhân bản từ câu "Xin cảm ơn" tiếng Việt,
đúng như năm câu nhắc của §6.2.8. Mỗi câu sinh với seed 0, 1, 2, độ dài đặt 0,28 s mỗi âm tiết cộng
0,15 s, rồi qua `shaped()` của `gen_voice.py`: 16 kHz, 16-bit, mono, cắt lặng, vuốt hai đầu, đỉnh nửa
thang. PhoWhisper-large (`vinai/PhoWhisper-large`, fp16) nghe lại bản 16 kHz. Nạp OmniVoice mất 28,8 s.

### 1.2 Kết quả

| Câu | Âm tiết | Độ dài giữ lại | Cỡ WAV | Thời gian sinh | PhoWhisper nghe ra |
|---|---:|---|---|---|---|
| "Lê Hùng." | 2 | 0,58–0,65 s | 18.604–20.844 B | 1,31–1,38 s | đúng 2/3; seed 1 ra "lê hồng" |
| "Đỗ Văn Việt." | 3 | 0,73–0,84 s | 23.404–26.924 B | 1,22–1,25 s | đúng 3/3 |
| "Nguyễn Thị Minh Anh." | 4 | 0,99–1,05 s | 31.724–33.644 B | 1,25–1,45 s | đúng 3/3 |
| "Xin chào Lê Hùng." | 4 | 0,97–1,11 s | 31.084–35.564 B | 1,26–2,19 s | đúng 2/3; seed 1 ra "lê hồng" |
| "Xin chào Đỗ Văn Việt." | 5 | 1,26–1,38 s | 40.364–44.204 B | 1,13–1,35 s | đúng 3/3 |
| "Xin chào Nguyễn Thị Minh Anh." | 6 | 1,64–1,68 s | 52.524–53.804 B | 1,25–1,95 s | đúng 3/3 |

16 trong 18 bản khớp từng chữ. Hai bản lệch là cùng một seed của cùng một tên ở cả hai câu, và lệch
đúng một thanh điệu, nên phải có bước nghe lại trước khi nộp.

Câu kèm "Xin chào" nặng gấp 1,6–2,2 lần tên trơn. KẾ HOẠCH §7.8 vì thế chỉ lưu tên và ghép với clip
`hello` cố định trên máy. Với ngân sách 1 MiB của thư mục `voice/`, tên 2–4 âm tiết cho khoảng 30–55
clip.

## 2. Zipformer 30M nghe lại cùng 18 bản, 09/12

### 2.1 Cách đo

Thăm dò một lần ở scratchpad. Người nghe là gói `sherpa-onnx-zipformer-vi-30M-int8-2026-02-09`, sha256
từng file khớp mục `asr_service` của `ml/configs/common/tts.yaml` bên esp-sr; sherpa-onnx 2.0.3,
`modified_beam_search`, 4 luồng CPU của laptop. Nó nghe đúng 18 file WAV 16 kHz của §1, không sinh lại
bản nào, nên hai người nghe được so trên cùng một tiếng. Tải và giải nén gói mất 4,9 s, nạp model 0,68 s.

### 2.2 Kết quả

| Câu | Zipformer nghe ra | Nghe một bản |
|---|---|---|
| "Lê Hùng." | đúng 2/3; seed 1 ra "lê hồng" | 13–17 ms |
| "Đỗ Văn Việt." | đúng 3/3 | 17–23 ms |
| "Nguyễn Thị Minh Anh." | đúng 3/3 | 17–19 ms |
| "Xin chào Lê Hùng." | đúng 2/3; seed 1 ra "xin chào lê hồng" | 18–28 ms |
| "Xin chào Đỗ Văn Việt." | đúng 3/3 | 23–24 ms |
| "Xin chào Nguyễn Thị Minh Anh." | đúng 3/3 | 24–30 ms |

Zipformer ra đúng phán quyết của PhoWhisper ở cả 18 bản: 16 bản khớp, hai bản lệch là seed 1 của
"Lê Hùng", lệch cùng một thanh điệu. Nó chạy trên CPU, nên OmniVoice không phải chia 4 GB của GPU.

## 3. Take `hello` của hai thứ tiếng, 09/12

### 3.1 Cách đo

Thăm dò một lần ở scratchpad, trong môi trường OmniVoice của esp-sr cộng sherpa-onnx 2.0.3. Mỗi thứ
tiếng 16 bản ứng viên, "Xin chào." và "Hello.": độ dài 0,55, 0,65, 0,75, 0,85 s nhân bốn seed 0–3,
giọng nhân bản từ bản "Xin cảm ơn" như mọi câu của KẾ HOẠCH §6.2.8. Zipformer của §2 nghe bản 16 kHz
sau `shaped()` và bản 24 kHz gốc. Độ giống giọng là cosine giữa vector ECAPA-TDNN
(`speechbrain/spkrec-ecapa-voxceleb`, speechbrain 1.1.2, CPU) của bản ấy và của `vi/thanks.wav` đã
commit; trên thước này mười câu đang có trong `assets` được 0,433–0,564.

### 3.2 Kết quả

| Thứ tiếng | Nghe đúng ở cả 16 kHz và 24 kHz | Giống giọng | Dài sau `shaped()` | Sinh một bản |
|---|---|---|---|---|
| vi | 16/16 ra "xin chào" | 0,298–0,508 | 0,49–0,76 s | 1,12–1,59 s |
| en | 14/16 ra "hello"; 0,75 s seed 0 và 0,85 s seed 3 ra "alo" ở 16 kHz | 0,289–0,519 | 0,52–0,74 s | 1,17–1,82 s |

Zipformer học tiếng Việt nhưng có "hello" trong vốn từ, nên kiểm được cả bản tiếng Anh. Theo luật của
KẾ HOẠCH §6.2.8, trong các bản nghe đúng lấy những bản cách bản giống giọng nhất không quá 0,05 rồi bản
ngắn nhất:

| Thứ tiếng | Bản giống nhất | Trong 0,05 | Giữ | Cỡ WAV |
|---|---|---|---|---|
| vi | 0,65 s seed 2: 0,508 | 0,65 s seed 2 (0,61 s), 0,55 s seed 3 (0,49 s), 0,75 s seed 1 (0,69 s) | 0,55 s seed 3: 0,49 s, 0,487 | 15.724 B |
| en | 0,55 s seed 0: 0,519 | chỉ bản ấy | 0,55 s seed 0: 0,53 s, 0,519 | 17.004 B |

## 4. Image `voice/` và hai clip `hello` đã commit, 09/12

### 4.1 Cách đo

`make fw-voices` dựng image của khối `voice/` từ `voice/uv.lock` (đúng phiên bản môi trường OmniVoice
của esp-sr, thêm sherpa-onnx), chạy trên RTX 3050 Laptop qua runtime `nvidia` của Docker Desktop và
ghi 12 câu vào `firmware/assets/sounds/`. Hai clip `hello` sinh ra được Zipformer của §2 nghe lại và
chấm giống giọng bằng thước của §3. `make fw-assets` cho cỡ bộ câu của mỗi thứ tiếng.

### 4.2 Kết quả

Mười câu đã có ra **đúng từng byte** như bản đã commit: image và môi trường của esp-sr cho cùng một
giọng. Image nặng 10,3 GB; lần chạy đầu phải cài `gcc` vào image, vì triton dựng launcher của kernel
Qwen3 bằng trình biên dịch C.

| Clip | Dài | Cỡ WAV | Zipformer nghe ra | Giống giọng |
|---|---|---|---|---|
| `vi/hello.wav` (0,55 s, seed 3) | 0,48 s | 15.404 B | "xin chào" | 0,497 |
| `en/hello.wav` (0,55 s, seed 0) | 0,55 s | 17.644 B | "hello" | 0,408 |

Cùng độ dài và seed, hai clip khác byte với bản thử ở §3 (0,49 s và 0,53 s): một take phụ thuộc
những take chạy trước nó trong cùng tiến trình, nên file đã commit mới là nguồn. Bản tiếng Anh giống
giọng thấp hơn cả mười câu đang có (0,433–0,564) nhưng nghe đúng chữ. Kể cả tiếng bíp, bộ tiếng Việt
chiếm 188.788 B và bộ tiếng Anh 210.228 B của vùng 327.680 B.

## 5. Lượt đồng bộ đầu tiên làm watchdog nổ, 09/12

### 5.1 Chuyện gì xảy ra

OTA lên 0.9.15 từ dashboard: máy khởi động bản mới lúc 21:24:48 và bị task watchdog reset lúc
21:25:12, chưa tới mốc 30 s để ký nhận slot, nên bootloader quay về 0.9.14 và máy báo
`OTA_ROLLED_BACK`. Bản fleet bật `CONFIG_ESP_TASK_WDT_PANIC`. Cũng 0.9.15, bản prod nạp qua cáp (chỉ
cảnh báo, không reset) in ba lần IDLE0 bị bỏ đói quá 5 s trong 75 s đầu. Giải mã bằng ELF của
`build_prod`: hai lần `ota_task` đang ở ECC của mbedtls (`mbedtls_ecdsa_verify`, `ecp_mul`), tức bắt
tay TLS của lượt đồng bộ giọng: một GET danh sách và một GET mỗi clip, liền nhau, ngay khi broker
lên; lần thứ ba là `cam_task` trong `drv_lcd_blit_frame`. Trong 30 ngày trước đó máy chỉ bị watchdog
reset một lần, 01/12.

### 5.2 Sau khi sửa

Lượt đầu chỉ chạy khi bản đang chạy đã ký nhận slot và máy đã lên 60 s, và `svc_voice` nghỉ 1 s sau
mỗi GET. Nạp bản prod ấy qua cáp và theo dõi 110 s từ lúc khởi động: không còn dòng `task_wdt` nào.

## 6. `hello` có dấu phẩy và chỗ nối ngắn lại, 09/12

### 6.1 Cách đo

Chủ repo nghe câu ghép "Xin chào" + tên trên kiosk thấy khựng ở chỗ nối. Clip `hello` của §4 đọc "Xin
chào." nên giọng hạ như cuối câu, và chỗ nối lặng hơn 200 ms: 120 ms đuôi của `hello`, 80 ms chèn
thêm, 30 ms đầu của clip tên. Thăm dò một lần ở scratchpad như §3, với "Xin chào," và "Hello,".

### 6.2 Kết quả

| Thứ tiếng | Nghe đúng ở cả 16 kHz và 24 kHz | Giống giọng | Giữ |
|---|---|---|---|
| vi | 15/16; 0,55 s seed 3 ra "xin chào các bạn" ở 24 kHz | 0,246–0,457 | 0,55 s seed 0: 0,51 s, 0,439 |
| en | 15/16; 0,75 s seed 0 ra "alo" ở 16 kHz | 0,271–0,492 | 0,55 s seed 0: 0,56 s, 0,489 |

`make fw-voices` trong image `voice/` ghi hai clip mới, mười câu còn lại giữ nguyên từng byte. Clip đã
commit: `vi/hello.wav` 0,50 s, 16.044 B, Zipformer nghe ra "xin chào", giống giọng 0,484;
`en/hello.wav` 0,57 s, 18.284 B, nghe ra "hello", giống giọng 0,340. Kể cả tiếng bíp, bộ tiếng Việt
chiếm 189.428 B và bộ tiếng Anh 210.868 B. Firmware cắt `hello` ở 40 ms sau mẫu cuối còn trên −40 dB
so với đỉnh, cắt tên ở 10 ms trước mẫu đầu như thế, và nối bằng 60 ms lặng. Chủ repo nghe lại trên
kiosk 🔬.

### 6.3 Nghe trên kiosk

Chủ repo nghe câu ghép hơi rè, trong khi "Xin cảm ơn" và câu nhắc lúc thêm người thì không. Ba clip tên đo sạch
như câu nhắc (độ tuần hoàn 0,86–0,88, phần khàn 2–10 %, không mẫu nào chạm đỉnh), nên không do TTS. Với bản
prod mang lượt đồng bộ ở ưu tiên của IDLE (§5), chủ repo nghe hết rè. Nguyên nhân chưa đo được: log chấm công
lúc rè không bắt được, và không có dòng `ring ran dry` nào trong lượt bắt log sau.

## 7. Câu `added` trước tên lúc thêm người, 09/12

### 7.1 Cách đo

Chủ repo muốn cuối lượt thêm người máy nói "Đã thêm" và tên. Thăm dò như §3, với "Đã thêm," và "Added,".

### 7.2 Kết quả

| Thứ tiếng | Zipformer nghe ra | Giống giọng | Giữ |
|---|---|---|---|
| vi | "đã thêm" ở 16/16 bản, cả 16 kHz lẫn 24 kHz | 0,208–0,373 | 0,65 s seed 2: 0,66 s, 0,373 |
| en | không bản nào ra "added": "ad", "adres", "à đẹp", "adidas" | 0,150–0,325 | không giữ |

Zipformer học tiếng Việt nên không kiểm được "Added"; không có người nghe kiểm thì không đưa câu ấy vào máy, và
màn tiếng Anh nói `saved` như cũ. `make fw-voices` ghi `vi/added.wav` 0,67 s, 21.484 B, Zipformer nghe ra "đã
thêm", giống giọng 0,367; mười hai câu kia giữ nguyên từng byte. Kể cả tiếng bíp, bộ tiếng Việt chiếm 210.912 B.
