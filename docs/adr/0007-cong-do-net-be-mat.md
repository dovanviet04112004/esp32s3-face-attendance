# ADR-0007 — Cổng độ nét bề mặt đứng cạnh model chống giả

- **Trạng thái**: Chấp nhận
- **Ngày**: 2026-12-06
- **Liên quan**: ADR-0004 (V1SE là model của nhánh, giữ nguyên); KẾ HOẠCH §3 lớp 2, §4.5.5d, §4.9, §6.2.1;
  `docs/measurements/antispoof/measurements.md` §46; §3 và §8 của
  `docs/thesis/nghien-cuu-chong-gia-mao-ov5640.md`; E8-T12, E9-T52

---

## Bối cảnh

ADR-0004 chọn V1SE khi board chưa có khung giấy nào: bằng chứng về đòn giấy lúc ấy là thử trực tiếp
và bộ ảnh in chụp bằng điện thoại. Ngày 06/12 chủ repo giơ một tấm ảnh thẻ in trước kiosk và được
chấm công. Chụp lại bằng chính OV5640 được 41 khung có mặt (antispoof §46): file INT8 trên lock cho
18 khung điểm sống từ 0,5 trở lên, cao nhất 0,994. Điểm đi theo tư thế giơ, nên giữ ảnh ở một tư thế
đạt là khung nào cũng đạt, và kiosk cấp quyền khi một khung đạt.

Hai lối ra đã có số đo từ trước và đều đóng:

- **Chỉnh `live_min`.** Khung ảnh in đạt sàn đứng ở 0,81–0,99, cùng dải với mặt thật.
- **Đổi model.** Các đợt quét model công khai (antispoof §41.9, §43, §45) đã để lại V1SE là model tốt
  nhất trong ngân sách của chip; ứng viên chuyên ảnh in là facenox thì cần crop 1,5×, 108,9 MMAC và
  arena vượt cap.

§3 của `nghien-cuu-chong-gia-mao-ov5640.md` đã đo một đại lượng không cần model trên ô mặt, tách mặt
thật khỏi màn hình trên 85 khung, nhưng chưa từng thử với giấy và chưa ghép được với model thời đó.

## Quyết định

Bước chống giả của `svc_vision` có **hai sàn**, và một khung phải đạt cả hai mới sang nhận diện:

1. `live ≥ live_min` — điểm sống của V1SE, 500‰, đi theo ảnh model như cũ.
2. `surface ≥ surface_min` — độ nét bề mặt của ô vuông 1,0× quanh hộp mặt, **45‰**.

Độ nét do `face_surface()` của nhánh chống giả trong `ai_engine` tính: lưới 81×81 trung bình vùng, độ
chói `77·R + 150·G + 29·B`, trung bình trị tuyệt đối Laplace bốn lân cận chia **trung bình độ chói**.
Sàn là ngưỡng vận hành, nằm ở NVS `vision/surface_min`, gieo từ `Kconfig`. Lần trượt sàn độ nét đếm
chung vào `kSpoofTries` với lần trượt `live_min`.

## Vì sao ghép hai sàn

| 128 khung OV5640 | Chỉ `live_min` | Chỉ độ nét 0,045 | Cả hai |
|---|---:|---:|---:|
| Mặt thật giữ (62) | 59 | 62 | 59 |
| Mặt thật qua cổng kiosk giữ (48) | 46 | 48 | 46 |
| Ảnh thẻ in lọt (41) | 18 | 0 | **0** |
| Màn hình lọt (25) | 0 | 22 | **0** |

Hai dấu hiệu hở ở hai chỗ khác nhau. Model đọc vành ngữ cảnh nên chặn mọi màn hình và mù với tấm ảnh
in cầm tay. Độ nét đọc chính bề mặt: ảnh in chụp lại sát ống kính vừa mất chi tiết vừa nhạt đi, nên cả
41 khung đứng ở 0,034 trở xuống trong khi mặt thật thấp nhất là 0,071; màn hình thì đủ nét để 22 khung
vượt sàn, và cả 22 bị model chặn. Ghép thêm sàn độ nét không làm mất khung mặt thật nào so với model
một mình.

## Vì sao chia cho trung bình độ chói

Đại lượng của file nghiên cứu chia lượng chi tiết cho **độ lệch chuẩn** của độ chói. Trên 128 khung nó
để mặt thật thấp nhất qua cổng kiosk (0,128) sát ngay ảnh in cao nhất (0,126), và bản `bench` dùng nó
với sàn 125‰ cho qua 5 trong 73 khung đạt `live_min` khi chủ repo thử lại tấm ảnh (antispoof §46.6).
Ảnh in nhạt nên độ lệch chuẩn của nó thấp, và chia cho số ấy là kéo ảnh in lên gần mặt thật. Chia cho
**trung bình** vẫn không đổi theo phơi sáng và gain mà giữ được độ tương phản: tỉ số giữa mặt thật thấp
nhất qua cổng và ảnh in cao nhất đi từ 1,01 lên 2,12 trên cùng các khung (antispoof §46.7).

## Đánh đổi

- **Biên hẹp, lệch về phía mặt thật.** Trên kiosk tấm ảnh đo cao nhất 0,038 qua 31 khung và mặt thật
  thấp nhất 0,059 ở hai lượt đứng sát (antispoof §46.9); 45‰ cách hai phía 1,18 và 1,31 lần. Lần thử ấy
  không có nhãn từng lượt, và năm khung lọt ở antispoof §46.6 không có ảnh thô để tính lại.
- **Một tấm ảnh, một buổi.** 🔬 Một tấm ảnh in khác, mặt thật dưới ánh sáng mạnh hơn phiên sáng nhất đang
  có (0,071–0,083) và phòng rất tối, nơi nhiễu cảm biến cộng vào tử số, đều chưa đo.
- **Ảnh in to bằng mặt thật giơ ở cự ly đứng chấm** nằm trong tiêu cự nên qua được sàn này; với đòn ấy
  chỉ còn model.
- **Giấy nét và tương phản cao vẫn qua.** Chân dung khắc trên tờ tiền qua cả hai sàn ở 49 trong 74
  phán quyết trên kiosk; độ nét của nó tới 0,052, tới 0,058 trên khung thô, trong khi mặt thật thấp
  nhất là 0,059 (antispoof §46.10). Sàn này đóng lỗ của ảnh nhạt và mờ, không đóng lỗ của mọi tờ giấy.
- **Thêm một ngưỡng vận hành** trong NVS và một phép tính mỗi lượt xác thực. 🔬 Thời gian trên board
  chưa đo; phép tính đọc tối đa một ô vuông cạnh 320 px của khung.
- **Không chống mặt nạ 3D.** Phạm vi của nhánh ở KẾ HOẠCH §3 không đổi.

## Phương án đã cân và bỏ

- **Bỏ phiếu nhiều khung trên điểm sống.** Điểm của ảnh in theo tư thế chứ không theo khung, nên các
  khung liên tiếp cùng đạt.
- **Nâng sàn của đại lượng chia độ lệch chuẩn.** Ở 0,140, vừa đủ vượt năm khung lọt 0,130–0,134, chỉ còn
  42 trong 48 khung mặt thật qua cổng đạt cả hai sàn (antispoof §46.4).
- **Phần dư độ nét trừ xu hướng cỡ mặt** ở §3.4 của `nghien-cuu-chong-gia-mao-ov5640.md`. Mặt trên ảnh
  thẻ nhỏ, đường xu hướng kéo ngưỡng xuống theo, và nó chỉ bắt 13/41 khung ảnh in.
- **So cỡ mặt với khoảng cách ToF.** VL53L1X đọc trường trống khi tờ tiền hay tấm ảnh nằm trước ống kính,
  và cả khi người đứng ở cự ly thường (antispoof §46.10).

## Hệ quả kéo theo

- KẾ HOẠCH §3 lớp 2 mục "Cổng độ nét bề mặt", §4.5.5d (`ILiveness::surface`, năm ngưỡng), §4.9, §6.2.1.
- `ai_engine`: `face_surface()` trong `antispoof/preproc.cpp`, `ai_engine_face_surface()`;
  `postproc/preproc.py` là bản đối chiếu, ca vàng `antispoof/preproc` mang thêm độ nét.
- `svc_vision`: `surface_min_score` trong ngưỡng, `surface_score` trong kết quả; `main` gieo
  `vision/surface_min`.
- E8-T12 chốt lại sàn khi có khung mặt thật ban ngày và thêm đòn giấy.
