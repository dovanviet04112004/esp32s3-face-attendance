# Giọng đọc tên trên kiosk

Số đo của KẾ HOẠCH §7.8: một clip tên sinh bằng giọng của §6.2.8 dài bao nhiêu, nặng bao nhiêu, mất
bao lâu, và PhoWhisper nghe lại có đúng tên không.

## Mục lục

- [1. Clip tên đầu tiên, 09/12](#1-clip-tên-đầu-tiên-0912)
  - [1.1 Cách đo](#11-cách-đo)
  - [1.2 Kết quả](#12-kết-quả)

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

17 trong 18 bản khớp từng chữ. Bản lệch là cùng một seed của cùng một tên ở cả hai câu, và lệch đúng
một thanh điệu, nên phải có bước nghe lại trước khi nộp.

Câu kèm "Xin chào" nặng gấp 1,6–2,2 lần tên trơn. KẾ HOẠCH §7.8 vì thế chỉ lưu tên và ghép với clip
`hello` cố định trên máy. Với ngân sách 1 MiB của thư mục `voice/`, tên 2–4 âm tiết cho khoảng 30–55
clip.
