# Máy chấm công nhận diện khuôn mặt trên ESP32-S3 — Kế hoạch triển khai

> 🔬 = số liệu phải đo trên board thật, không được lấy từ tài liệu.

---

## Mục lục

- [1. Ba model + link + dữ liệu train](#1-ba-model--link--dữ-liệu-train)
  - [1.1 Bảng model](#11-bảng-model)
  - [1.2 Dữ liệu train — từng model](#12-dữ-liệu-train--từng-model)
  - [1.3 Quy tắc chia dữ liệu](#13-quy-tắc-chia-dữ-liệu)
  - [1.4 License](#14-license)
- [2. Phần cứng — bảng lắp mạch từng chân](#2-phần-cứng--bảng-lắp-mạch-từng-chân)
  - [2.1 Chân camera OV5640 — cố định trên board (chỉ để khai báo trong code)](#21-chân-camera-ov5640--cố-định-trên-board-chỉ-để-khai-báo-trong-code)
  - [2.2 Chân CẤM dùng](#22-chân-cấm-dùng)
  - [2.3 Bảng đấu nối ngoại vi](#23-bảng-đấu-nối-ngoại-vi)
  - [2.4 Chân trống sau khi lắp hết](#24-chân-trống-sau-khi-lắp-hết)
  - [2.5 Ngân sách nguồn](#25-ngân-sách-nguồn)
  - [2.6 Datasheet](#26-datasheet)
- [3. Kỹ thuật tối ưu model — 6 lớp](#3-kỹ-thuật-tối-ưu-model--6-lớp)
  - [Lớp 1 — Kiến trúc (làm TRƯỚC khi train)](#lớp-1--kiến-trúc-làm-trước-khi-train)
  - [Lớp 2 — Huấn luyện](#lớp-2--huấn-luyện)
  - [Lớp 3 — Nén cấu trúc](#lớp-3--nén-cấu-trúc)
  - [Lớp 4 — Lượng tử hoá](#lớp-4--lượng-tử-hoá)
  - [Lớp 5 — Runtime ESP32-S3](#lớp-5--runtime-esp32-s3)
  - [Lớp 6 — Đo lường (làm song song, không để cuối)](#lớp-6--đo-lường-làm-song-song-không-để-cuối)
  - [3.7 Thang lượng tử hoá và quy trình đưa model lên chip](#37-thang-lượng-tử-hoá-và-quy-trình-đưa-model-lên-chip)
  - [3.8 Arena dùng chung — công thức đúng](#38-arena-dùng-chung--công-thức-đúng)
  - [Pipeline train](#pipeline-train)
- [4. Cấu trúc repo](#4-cấu-trúc-repo)
  - [4.1 Tổng thể](#41-tổng-thể)
  - [4.2 `contracts/` — nguồn sự thật duy nhất](#42-contracts--nguồn-sự-thật-duy-nhất)
  - [4.3 Quy ước áp dụng cho cả repo](#43-quy-ước-áp-dụng-cho-cả-repo)
  - [4.4 `ml/` — Python](#44-ml--python)
  - [4.5 `firmware/` — ESP-IDF](#45-firmware--esp-idf)
  - [4.6 `backend/` — NestJS + TypeScript](#46-backend--nestjs--typescript)
  - [4.7 `frontend/` — Next.js trên Vercel](#47-frontend--nextjs-trên-vercel)
  - [4.8 `deploy/` — Docker trên VPS](#48-deploy--docker-trên-vps)
  - [4.9 Cấm hardcode — mỗi hằng số có đúng một nguồn](#49-cấm-hardcode--mỗi-hằng-số-có-đúng-một-nguồn)
- [5. Bảng task FreeRTOS + chia core + IPC](#5-bảng-task-freertos--chia-core--ipc)
  - [5.1 Nguyên tắc chia core](#51-nguyên-tắc-chia-core)
  - [5.2 Bảng task](#52-bảng-task)
  - [5.3 Bảng Queue / Mutex / Semaphore / EventGroup](#53-bảng-queue--mutex--semaphore--eventgroup)
  - [5.4 Các mức nghỉ và đường đánh thức](#54-các-mức-nghỉ-và-đường-đánh-thức)
- [6. Bộ nhớ và định dạng lưu trữ](#6-bộ-nhớ-và-định-dạng-lưu-trữ)
  - [6.1 Phân vùng Flash 16 MB (`partitions.prod.csv`)](#61-phân-vùng-flash-16-mb-partitionsprodcsv)
  - [6.2 Bố cục dữ liệu trên thiết bị](#62-bố-cục-dữ-liệu-trên-thiết-bị)
  - [6.3 Bảng dữ liệu — nằm ở đâu và vì sao](#63-bảng-dữ-liệu--nằm-ở-đâu-và-vì-sao)
  - [6.4 Ngân sách SRAM 512 KB](#64-ngân-sách-sram-512-kb)
- [7. Backend, Frontend, Deploy](#7-backend-frontend-deploy)
  - [7.1 Luồng dữ liệu tổng thể](#71-luồng-dữ-liệu-tổng-thể)
  - [7.2 Bảo mật — checklist](#72-bảo-mật--checklist)
  - [7.3 Vòng đời thiết bị — từ dây chuyền tới lúc thu hồi](#73-vòng-đời-thiết-bị--từ-dây-chuyền-tới-lúc-thu-hồi)
  - [7.4 Broker hỏi `api`, tài khoản dịch vụ ở lại bảng nội bộ](#74-broker-hỏi-api-tài-khoản-dịch-vụ-ở-lại-bảng-nội-bộ)
  - [7.5 Vòng đời nhân viên — server giữ danh tính, máy giữ khuôn mặt](#75-vòng-đời-nhân-viên--server-giữ-danh-tính-máy-giữ-khuôn-mặt)
  - [7.6 Đổi Wi-Fi trên màn hình, không qua dây](#76-đổi-wi-fi-trên-màn-hình-không-qua-dây)
  - [7.7 Phát hành và cập nhật — máy đưa bản lên, người chỉ bấm](#77-phát-hành-và-cập-nhật--máy-đưa-bản-lên-người-chỉ-bấm)
  - [7.8 Giọng đọc tên — máy có GPU sinh, máy chủ giữ, kiosk tải về](#78-giọng-đọc-tên--máy-có-gpu-sinh-máy-chủ-giữ-kiosk-tải-về)
- [8. Thứ tự thực hiện](#8-thứ-tự-thực-hiện)
- [9. Quản trị nhân sự — từ bảng chấm công thành hệ HR](#9-quản-trị-nhân-sự--từ-bảng-chấm-công-thành-hệ-hr)
  - [9.1 Ranh giới: cái gì thuộc phần này, cái gì không](#91-ranh-giới-cái-gì-thuộc-phần-này-cái-gì-không)
  - [9.2 Ba chỗ một hệ chấm công thuần không đỡ nổi quy mô này](#92-ba-chỗ-một-hệ-chấm-công-thuần-không-đỡ-nổi-quy-mô-này)
  - [9.3 Mô hình dữ liệu](#93-mô-hình-dữ-liệu)
  - [9.4 Vai trò và phạm vi nhìn thấy](#94-vai-trò-và-phạm-vi-nhìn-thấy)
  - [9.5 Nghỉ phép](#95-nghỉ-phép)
  - [9.6 Lương](#96-lương)
  - [9.7 Thuế và bảo hiểm là dữ liệu, không phải hằng số trong code](#97-thuế-và-bảo-hiểm-là-dữ-liệu-không-phải-hằng-số-trong-code)
  - [9.8 Từ lượt chấm công thành ngày công](#98-từ-lượt-chấm-công-thành-ngày-công)
  - [9.9 Truy vấn khi số nhân viên lên hàng chục nghìn](#99-truy-vấn-khi-số-nhân-viên-lên-hàng-chục-nghìn)
  - [9.10 Cổng nhân viên và cổng quản lý](#910-cổng-nhân-viên-và-cổng-quản-lý)
  - [9.11 Phiếu lương gửi đi bằng đường nào](#911-phiếu-lương-gửi-đi-bằng-đường-nào)
  - [9.12 Giao diện: nhịp của một hệ quản trị nhân sự](#912-giao-diện-nhịp-của-một-hệ-quản-trị-nhân-sự)
  - [9.13 Bản đồ phân hệ đầy đủ](#913-bản-đồ-phân-hệ-đầy-đủ)
  - [9.14 Vòng đời nhân viên là xương sống nối các phân hệ](#914-vòng-đời-nhân-viên-là-xương-sống-nối-các-phân-hệ)
  - [9.15 Kiến trúc thông tin: ba loại màn hình, không phải một danh sách dài](#915-kiến-trúc-thông-tin-ba-loại-màn-hình-không-phải-một-danh-sách-dài)
  - [9.16 Các phân hệ mở rộng: quyết định đáng ghi trước](#916-các-phân-hệ-mở-rộng-quyết-định-đáng-ghi-trước)
  - [9.17 Mười hai việc người lao động thật sự cần](#917-mười-hai-việc-người-lao-động-thật-sự-cần)
  - [9.18 Mười hai việc HR thật sự cần](#918-mười-hai-việc-hr-thật-sự-cần)
  - [9.19 Nghĩa vụ pháp lý ở Việt Nam](#919-nghĩa-vụ-pháp-lý-ở-việt-nam)
  - [9.20 Sáu thứ cắt ngang mọi phân hệ](#920-sáu-thứ-cắt-ngang-mọi-phân-hệ)
  - [9.21 Điện thoại: thiết bị chính của phần lớn người dùng](#921-điện-thoại-thiết-bị-chính-của-phần-lớn-người-dùng)
  - [9.22 Dữ liệu: cái gì mất được, cái gì không](#922-dữ-liệu-cái-gì-mất-được-cái-gì-không)
  - [9.23 Nhiều người, nhiều thiết bị, nhiều bản chạy](#923-nhiều-người-nhiều-thiết-bị-nhiều-bản-chạy)
  - [9.24 Nhật ký kiểm toán: một bảng, một câu hỏi, một bộ từ vựng](#924-nhật-ký-kiểm-toán-một-bảng-một-câu-hỏi-một-bộ-từ-vựng)
- [Nguồn tham khảo](#nguồn-tham-khảo)

---

## 1. Ba model + link + dữ liệu train

### 1.1 Bảng model

| Nhánh | Model | Link code / weight | Thông số | License |
|---|---|---|---|---|
| **Detect** | **YuNet (yunet_n)** | Train: [ShiqiYu/libfacedetection.train](https://github.com/ShiqiYu/libfacedetection.train) · ONNX + INT8 tham chiếu: [opencv_zoo](https://github.com/opencv/opencv_zoo/tree/main/models/face_detection_yunet) | **75.856 params**; WIDER FACE val Easy/Med/Hard **0.884 / 0.866 / 0.750** đo ở **độ phân giải gốc**, không phải ở 160×120 của dự án này (§3 lớp 2); ra box **+ 5 landmark** | **MIT** |
| **Anti-spoof** | **MiniFASNetV1SE** của minivision, nhập nguyên trọng số, ba khối SE giữ Sigmoid, đọc crop ngữ cảnh 2,7× (ADR-0004). Trên **ESP-DL** chạy bản **PReLU nguyên** (run `0118`), vì ESP-DL có kernel PReLU; trên **TFLM** chạy Q1 `.tflite` của cùng run `0118` (PReLU nguyên), giữ làm đối chứng (ADR-0005, E9-T51) | [minivision-ai/Silent-Face-Anti-Spoofing](https://github.com/minivision-ai/Silent-Face-Anti-Spoofing) — trọng số `4_0_0_80x80_MiniFASNetV1SE.pth`, kiến trúc ở `src/model_lib/MiniFASNet.py` | **431.958 params**, 42,7 MMAC @80×80; spoof **73 ms** trên board với ESP-DL (hàng `int16_top1`, ADR-0006), **780 ms** với TFLM (`runtime_compare.md`); student distill width 32 (ADR-0003) 262.875 params, 234 ms trên TFLM, giữ làm phương án nhẹ | Apache-2.0 (code và weight upstream) |
| **Recognition** | **MobileFaceNet-ECA**, nhập nguyên trọng số `mobilefacenet_arcface_ms1m` của FRBench (ArcFace, train trên MS1M), chạy trên **ESP-DL** (ADR-0005). Trên **TFLM** chạy Q1 `.tflite` của cùng run `2106`, giữ làm đối chứng (E9-T51) | Trọng số: bản phát hành `weights-v1.0.0` của [HKU-TASR/FRBench](https://github.com/HKU-TASR/FRBench), sha256 bắt đầu `0a6c62d8ae6ce2d4`. Kiến trúc theo `backbone/mobilefacenet.py` của [cavaface](https://github.com/cavalleria/cavaface) mà FRBench dùng lại | **1,20M params**, 112×112, embedding 512-D; INT8 ESP-DL (hàng `qat`, ADR-0006) mô phỏng trên host đạt LFW 0,9962, CFP-FP 0,9459, AgeDB 0,9623; 246 ms trên board (`runtime_compare.md`) | Research-only ⚠️ (code MIT, trọng số train trên MS1M) |

**Hai ràng buộc thiết kế quyết định bộ 3 này:**
> **Landmark chỉ có ở `train`.** Bộ `retinaface_gt_v1.1` không gán landmark cho `val`, nên
> tập đo NMSE landmark phải cắt ra từ chính `train` và không giao với phần đem train. Đo
> landmark trên `val` gốc là đo trên nhãn không tồn tại. Box thì `val` vẫn đủ, AP vẫn đo bình thường.

- Detect **bắt buộc phải ra 5 landmark**, nếu không thì không align được mặt trước khi vào MobileFaceNet, accuracy nhận diện rớt mạnh. YuNet ra sẵn 5 điểm.
- Anti-spoof là **một backbone, một lượt mỗi mặt**. Bản deploy là V1SE nhập (bảng dưới) và
  đọc crop 2,7× đúng như lúc nó được train; student tự train `minifasnet_v2_se` đọc **crop mặt
  1,0×** vì lý do ở phần còn lại của đoạn này, và `kFaceScale` đi theo model đang nạp (§3).
  Bản tham chiếu minivision dùng hai
  backbone (1,0× và 2,7×) rồi ghép; student không ghép, vì đo trên 111 khung
  camera (`measurements/antispoof` §22) thì nhánh 2,7× **phân loại căn phòng thay cho khuôn
  mặt**: CelebA-Spoof để mặt thật trong ảnh sự kiện studio và mặt giả trong phòng thường,
  nên nhánh ngữ cảnh học đúng cái đó và phủ quyết mặt thật đứng trước cửa gỗ — 0,98 khi
  chỉ nhìn mặt, 0,20 khi thấy cả nền, và ghép mặt sang nền khác là đổi kết luận theo cả
  hai chiều. Bỏ nhánh wide thì model chỉ còn đọc được kết cấu da và moiré, đúng thứ định
  nghĩa bài toán, và suy luận còn **một lượt** mỗi mặt. Giá phải trả là mất cách bắt mép
  giấy hay viền màn hình nằm ngoài mặt: bịt nhánh wide đẩy điểm
  một tập ảnh thẻ từ 0,0035 lên 0,3195 (vẫn dưới ngưỡng), nên **APCER là điều kiện nghiệm
  thu bắt buộc** của nhánh này, ngang hàng BPCER.

**Ngân sách `models_0` — kích thước file thật, không phải ước lượng:**

| Nhánh | TFLM `.tflite` (đối chứng) | ESP-DL `.espdl` (deploy) |
|---|---|---|
| Detect (YuNet `1616`) | 159 KB | 193 KB, hàng `mse+clip_as_relu` |
| Anti-spoof (V1SE nhập `0118`) | 617 KB | 577 KB, hàng `int16_top1` |
| Recognition (MobileFaceNet-ECA `2106`) | 1.503 KB | 1.346 KB, hàng `qat` |
| **Tổng** | **2.279 KB** | **2.116 KB** trong **2,25 MB** (§6.1) |

File `.espdl` mang thêm hai thứ `.tflite` không có: một cặp vector kiểm thử (đầu vào + đầu ra)
để `model->test()` so trên chip, và trọng số conv đệm lên bội 16 kênh theo bố cục N16HWC16 của
kernel ESP-DL. Với detect, hai khoản ấy làm `.espdl` lớn hơn `.tflite` của cùng run; với spoof và
recog thì `.espdl` vẫn nhỏ hơn. Recog nặng nhất vì là mạng lớn nhất: width 64 cộng 15 khối ECA.
Số của bộ ESP-DL đo trên đúng file `make quant-deploy` khoá vào lock (hàng của ADR-0006).

### 1.2 Dữ liệu train — từng model

Cột **Nguồn thật** là chỗ dữ liệu được lấy về, không phải trang chủ của dataset. Nhiều bộ
gốc nằm sau Google Drive hoặc sau thoả thuận ký tay; nơi nào có mirror công khai thì dùng
mirror, và ghi rõ mirror nào để lần sau lấy lại được đúng bản đó.

**Nhánh detect**

| Dữ liệu | Nguồn thật | Kích thước | Vai trò |
|---|---|---|---|
| WIDER FACE ảnh | HF `wider_face` | train 1.37 GB / 12.880 ảnh · val 346 MB / 3.226 ảnh · split 3.4 MB | ảnh train và val |
| Bộ chấm điểm WIDER | `eval_tools.zip` của nhóm tác giả | 8.4 MB | **định nghĩa Easy/Medium/Hard** — không có nó thì mọi ngưỡng AP trong tài liệu này vô nghĩa |
| Nhãn 5 landmark | `retinaface_gt_v1.1.zip`, Google Drive của insightface | 4.49 MB | nhãn box + landmark |

Nhãn thật sự có bao nhiêu, đo trên file chứ không lấy từ tài liệu:

| Split | Ảnh | Mặt | Mặt có đủ 5 landmark |
|---|---|---|---|
| train | 12.880 | 159.393 | **75.913** |
| val | 3.226 | 39.697 | **0** |
| test | 16.097 | 0 | 0 |

> **Landmark chỉ tồn tại ở `train`.** Tập đo NMSE landmark phải cắt ra từ `train` và không
> giao với phần đem train. Đo landmark trên `val` là đo với nhãn không tồn tại. Box thì
> `val` đủ, AP đo bình thường. `test` chỉ có danh sách tên ảnh, không dùng được để đo gì.

**Nhánh anti-spoof**

| Dữ liệu | Nguồn thật | Kích thước | Vai trò |
|---|---|---|---|
| CelebA-Spoof | HF `Ar4ikov/celebA_spoof` (**parquet**, không phải layout gốc) | 67.1 GB | train MiniFASNet |
| NUAA Imposter | HF `akahana/anti-spoofing-nuaaaa` | 376 MB | test khác miền — ảnh in |
| UniqueData live + replay | HF `UniqueData/anti-spoofing_Real` + `_replay` | 542 MB + 702 MB: **29 video người thật** (kèm selfie) và **30 clip phát lại chính những người đó** trên màn hình, 30 danh tính | **hai vai**: **train** từ arm 14/09 — đây là cặp đối chứng đúng nghĩa (cùng người, cùng phòng, cùng kiểu chụp, khác đúng tấm màn hình), nên phong cách ảnh không tách được hai lớp và model buộc phải tìm cái màn hình. Giá trị nằm ở **phía thật**, không phải phía tấn công: model bắt phía phát lại tốt (trung vị 0,151) nhưng **từ chối 45,9% khung mặt thật** (số đo 40.5) vì người thường trong phòng thường không giống ảnh studio của CelebA-Spoof — đây là nguồn duy nhất phạt model vì lỗi đó. Lấy khung trải đều và **bỏ hai đầu mỗi clip**: khung đầu của trình phát mang nút ▶ đè lên mặt, để nguyên là đẻ ra một đường tắt mới. Tách **theo người**, không danh tính nào nằm ở cả train và val. Số thật là 30 người chứ không phải số khung — khung trong cùng clip gần trùng nhau, nên cân bằng bằng tỉ trọng chứ không bằng nhân bản |
| AxonData face-anti-spoofing | HF `AxonData/face-anti-spoofing-dataset` | 4.94 GB | test khác miền — video, có **mặt nạ latex 3D** |
| LCC-FASD | Bản Kaggle [`faber24/lcc-fasd`](https://www.kaggle.com/datasets/faber24/lcc-fasd), script `00_fetch_raw.sh` tải bằng token Kaggle khai trong `ml/.env`, không form; [bài báo gốc](https://csit.am/2019/proceedings/PRIP/PRIP3.pdf) (ID R&D 2019) không vào được — **đã tải 11/09/2026** | 5,19 GB, 18.827 PNG: training 1.223 thật / 7.076 giả, development 405 / 2.543, evaluation 314 / 7.266; bố cục `LCC_FASD/LCC_FASD_{training,development,evaluation}/{real,spoof}/` | **hai vai**: split `training` (8.299 ảnh) **trộn vào train** từ arm 11/09, **một lần**, vì đây là bộ duy nhất có thật và giả **chụp lại bằng điện thoại trong cùng loại phòng thường** — đúng thứ CelebA-Spoof thiếu (§3, cảnh làm đường tắt). Không nhân bản: model đã đạt **AUC 1,0000** trên chính bộ này (số đo 40.4), nên mỗi lần lặp thêm là một lần tiêu sức vào ca đã thắng, trong khi kênh chưa giải được chỉ có 2% pool (số đo 40.6); giữ đúng một lần để miền ấy không bị quên; split `evaluation` (7.580 ảnh) là test khác miền, không bao giờ train; `development` (2.948 ảnh) đi vào **val** cùng 10 shard CelebA, để ngưỡng khớp trên hai miền chứ không một. **Không phải identity-disjoint**: `training` và `development` trùng 12 người, `evaluation` ẩn danh nên không kiểm được (`DU_LIEU` §4.2b), nên số trên `evaluation` của arm có trộn phải ghi kèm cảnh báo. Ảnh đã được tác giả cắt sẵn quanh mặt, nên crop 1,0× của detector nằm trong ảnh cắt đó |
| SynthASpoof | Google Drive **công khai** (`SynthASpoof.zip`, id ghi trong manifest, script `00_fetch_raw.sh` tải bằng gdown), [GitHub](https://github.com/meilfang/synthaspoof) — **đã tải 11/09/2026** | zip 12,36 GB, 103.797 PNG 256×256 đã cắt mặt: 25.000 thật tổng hợp (`BonaFide`) + 78.797 tấn công (`PAs/`: in 3.800, phát lại Samsung 24.999, iPad 24.998, webcam 25.000) | **hai vai**, tách theo ảnh và **giữ từng kênh là một nguồn riêng ở cả hai nhánh**: **test** lấy 2.000 ảnh trải đều mỗi kênh (10.000, đọc APCER theo thiết bị chụp lại); **train** lấy phần còn lại với **hạn mức đặt theo độ khó đã đo** (số đo 40.5) — `iPad_ReplayAttack` là kênh duy nhất model chưa giải (AUC 0,8729, trung vị tấn công 0,809, cùng hạng với đòn thật của board) nên lấy tối đa, còn `Samsung`, `webcam`, `print` đã ở 0,97–0,98 nên chỉ giữ mức đủ để không quên. **Gộp bốn kênh thành một nguồn là sai**: `train_split` khi đó không nâng được iPad mà không nâng kèm ba kênh dễ, và đó chính là cách kênh khó tụt xuống 2% pool (số đo 40.6). Mặt thật là ảnh sinh, nên bộ này không thay được ảnh thật của camera — bài báo gốc cũng train trên nó và test trên bộ thật. CC BY-NC-SA 4.0, chỉ nghiên cứu, không sản phẩm |
| MS1MV3 — mượn từ nhánh recognition | HF `gaunernst/ms1mv3-recordio`, đã cắt sẵn ở `interim/recognition/ms1mv3_shards` cho §1.2 nhánh nhận diện | 28 GB, 518 shard, **93.431 danh tính**, ≈ 5,2 triệu ảnh mặt căn chỉnh 112×112 | **train, chỉ phía thật** từ arm 14/09. Lý do là một phép đo, không phải thiếu số lượng: trên khung OV5640 chụp dưới đèn huỳnh quang, **không đặc trưng màu nào tách nổi mặt thật khỏi ảnh giả** — `chroma_hp` 0,5397, `sat_mean` **0,3889 tức đảo chiều** (số đo 40.8), trong khi cùng model ở phòng khớp sáng đạt 0,9932. Phía thật của pool quá hẹp nên độ bão hoà **tách được hai lớp ngay trong tập train**, và model học đúng lối tắt đó. Lấy **một ảnh mỗi danh tính**, rải bước nhảy qua shard, cỡ 20.000 ảnh: mục tiêu là **bề rộng người và ánh sáng**, không phải số lượng. Khi phía thật trải khắp dải bão hoà thì đại lượng ấy hết tách được hai lớp, và mạng buộc bỏ trục đó — dữ liệu làm việc mà nới augment không làm được (`measurements/antispoof` §39 đã bác đường nới augment). **Giữ dưới mức các nguồn ghép cặp**: đổ ồ ạt một nguồn vào một lớp là dựng lại đúng confound của `measurements/antispoof` §22.3, lần này thành "ảnh web = thật". Ảnh web nên một phần nhỏ có thể tự nó là bản chụp lại; với 93.431 danh tính thì đó là nhiễu nhãn, không phải thiên lệch |
| Tập spoof tự thu | tự thu bằng OV5640 | vài chục clip ngắn, phủ **điều kiện** (phòng, giờ, người, vật liệu tấn công) — không cần nhiều | **kiểm chất lượng cuối**, không bao giờ train |

> **Không dùng OULU-NPU, CASIA-MFSD, Replay-Attack, MSU-MFSD.** Cả bốn bắt gửi bản cam kết
> ký tay qua email và chờ nhiều tuần. Bốn bộ trên thay được **chức năng** của chúng — dữ
> liệu thu độc lập, khác miền với tập train — nhưng **không thay được khả năng so số trực
> tiếp** với bảng trong bài báo CDCN++ hay MiniFASNet, và không có giao thức OULU P1–P4.
> Báo cáo phải ghi đúng như vậy, không được trình bày như thể đã chạy trên benchmark chuẩn.

**`ml/bench/live_demo.py` là công cụ nhìn, không phải phép đo.** Nó chạy đủ chuỗi
detect → align → spoof → recog trên webcam của máy host để thấy pipeline hoạt động ở thời
gian thực, kèm nút đăng ký mặt ngay trên trang phục vụ. Webcam host **không phải OV5640**:
khác cảm biến, khác ống kính, khác đường xử lý ảnh. Số nó in ra không được đưa vào bảng
nghiệm thu và không thay được "tập spoof tự thu" ở bảng trên.

**Từ khi board có màn LCD, đường nghiệm thu không đi qua PC nữa.** Xem thì xem preview
chạy trên chính LCD (E7-T11); thu dữ liệu thì ghi khung xuống partition `storage` rồi kéo
về bằng `parttool.py`, không stream qua serial. Hai thay đổi này bỏ được hai nguồn sai lệch
mà §9 của `docs/measurements/antispoof/` đã đo: khung không còn bị nén lần thứ hai để
truyền đi, và ảnh nghiệm thu sinh ra từ đúng cảm biến, đúng ống kính, đúng cấu hình thu của
thiết bị thật. `live_demo.py` và `cam_bridge.py` ở lại, nhưng chỉ để lặp nhanh khi sửa
model trên PC — không phải đường nghiệm thu.

Kho mặt đã đăng ký nằm ở `ml/artifacts/recognition/gallery.npz`, khung chụp lại từ nút
"Chụp khung này" nằm ở `ml/artifacts/antispoof/snaps/` — cả hai trong vùng gitignore, vì
embedding và ảnh khuôn mặt là dữ liệu sinh trắc và §6 cấm commit. Mỗi lần chụp ghi bốn file
cùng tên gốc: khung gốc, crop `tight`, crop `wide`, và JSON kèm điểm số cùng tỉ lệ mà mỗi
crop thực sự đạt được — số cuối là thứ đọc một điểm thấp phải đối chiếu (§3).

**Nhánh recognition**

| Dữ liệu | Nguồn thật | Kích thước | Vai trò |
|---|---|---|---|
| MS1MV3 | HF `gaunernst/ms1mv3-recordio` (`train.rec` + `train.idx` + `property`) | 27.4 GB | train — **mặc định** |
| Glint360K | HF `gaunernst/glint360k-wds-gz` (**webdataset `.tar.gz`**, đã shard sẵn) | 122 GB / 1385 shard | train — khi cần nhiều ID hơn |
| LFW · CFP-FP · AgeDB-30 | HF `gaunernst/face-recognition-eval` (`.bin` chuẩn insightface) | 488 MB cả bộ | đo TAR@FAR |
| CFP-FF · CALFW · CPLFW | cùng repo trên, đi kèm sẵn | — | thêm chiều đánh giá, không tốn lần tải riêng |
| Tên người của LFW | `pairs.txt` gốc của LFW trên figshare (`files/5976006`), đúng bản `sklearn.datasets.fetch_lfw_pairs` tải | 155 KB | gắn tên cho 7.701 ảnh của `lfw.bin`, ghép **29,6 triệu cặp khác người** để đo tỉ lệ nhận nhầm của `match_min` |
| Tập nhân viên tự thu | tự thu | ≥2.000 ảnh | đo trên đúng người sẽ dùng máy |

MS1MV3 là mặc định chứ không phải phương án dự phòng: bản `recordio` chỉ 27.4 GB, đúng
định dạng `recordio_to_wds.py` đọc được, nên chạy được toàn bộ pipeline sớm hơn nhiều.
Glint360K để dành khi số ID trở thành giới hạn thật, đo được chứ không phỏng đoán.

MS1MV3 là dữ liệu của các run recog **tự train** — trong đó có bản w32 `1750`, đối chứng TFLM trước E9-T51.
Trọng số recog chạy trên ESP-DL thì **không** train trên dữ liệu của dự án: FRBench train chúng
trên MS1M bằng ArcFace, và dự án nhập nguyên (§3 lớp 2). LFW · CFP-FP · AgeDB-30 vẫn là thước
đo chung cho cả hai, nên hai bản so được với nhau trên cùng bộ số.

Sáu bộ `.bin` chỉ mang 18.998 cặp khác người, nên tỉ lệ nhận nhầm đo trên chúng chỉ chặn được dưới
~1,6·10⁻⁴ mỗi phép so, trong khi kiosk so một khuôn mặt với mọi mẫu đã đăng ký. `lfw.bin` không mang
tên người; `pairs.txt` khớp nó từng ô (6.000/6.000 cờ cùng người, 7.701 ảnh mỗi ảnh đúng một tên), nên
mọi cặp hai người khác nhau trong 4.281 người của bộ ấy đều thành phép đo.

**Dùng cho cả ba nhánh**

| Dữ liệu | Vai trò |
|---|---|
| Ảnh OV5640 tự thu (≥2.000, đủ dải sáng và khoảng cách) | validate cuối (`test_device`); calib INT8 khi đủ ảnh (E3-T7), tới lúc ấy PTQ hiệu chuẩn trên 300 ảnh val của từng nhánh |

### 1.3 Quy tắc chia dữ liệu

- **Identity-disjoint** cho recognition: một người không được xuất hiện ở cả train và val/test.
- Anti-spoof **giữ nguyên chia train/valid/test của upstream**. Mirror CelebA-Spoof không mang nhãn identity nên không tự kiểm identity-disjoint được; chia lại là phá luôn sự tách của giao thức gốc mà không có gì thay thế.
- Ảnh OV5640 tự thu tách 2 phần **không giao nhau**: `calib/` (300 ảnh, dùng cho PTQ khi đủ ảnh, E3-T7) và `test_device/` (validate cuối, đã có 125 khung). Chưa có `calib/` thì PTQ hiệu chuẩn trên 300 ảnh val của từng nhánh.
- Calib chỉ lấy từ **ảnh live**; một khung spoof lọt vào tập PTQ sẽ kéo dải activation về phía tấn công.
- Tập đo landmark cắt từ `train` của detect, không giao với phần đem train (§1.2).
- File split lưu `.txt` và **commit vào git** (`ml/data/splits/`, bố cục ở §4.4.2) — kèm `SPLIT.md` ghi seed và sha256 để tái lập kết quả.

### 1.4 License

Toàn bộ chain dính research-only ở ít nhất một mắt xích (dataset nhận diện, dataset anti-spoof). Với đồ án tốt nghiệp là hợp lệ. Nếu thương mại hoá phải thay: Glint360K → dataset có license thương mại; CelebA-Spoof → tự thu. Ghi rõ trong báo cáo. Code của cả ba kiến trúc là MIT hoặc tương đương; ràng buộc nằm ở **dữ liệu và weight tham chiếu**, không ở kiến trúc.

Hai bộ trọng số nhập mang theo nghĩa vụ ghi nguồn của chính chúng. MiniFASNetV1SE là Apache-2.0.
MobileFaceNet-ECA của FRBench có code MIT, nên `model/mobilefacenet_eca.py` giữ thông báo bản quyền
MIT của kho gốc; trọng số train trên MS1M nên chỉ dùng cho nghiên cứu, cùng hạng với MS1MV3 mà các
run tự train dùng. Báo cáo ĐATN ghi rõ nhánh nào tự train, nhánh nào nhập trọng số, và nhập từ đâu.

---

## 2. Phần cứng — bảng lắp mạch từng chân

**Board**: ESP32-S3-CAM (GOOUUU / ESP32-S3-WROOM-1 **N16R8**) — 16MB Flash, 8MB **Octal** PSRAM, camera OV5640 hàn sẵn qua đế DVP.
**Pinout camera**: giống `CAMERA_MODEL_ESP32S3_EYE` trong `camera_pins.h`.

**Thứ tự chân trên hai hàng của board**, đọc từ trên xuống với **cạnh USB quay xuống dưới**.
Các bảng §2.1–§2.3 nói chân nào đi đâu; bảng này nói chân nào nằm ở đâu, và board đế cần
đúng nửa sau. Nguồn: sơ đồ silkscreen ở `GOOUUU_ESP32-S3-CAM` (§2.6).

| # | Hàng trái | # | Hàng phải |
|---|---|---|---|
| 1 | `3V3` | 1 | `IO43` |
| 2 | `EN` | 2 | `IO44` |
| 3 | `IO4` | 3 | `IO1` |
| 4 | `IO5` | 4 | `IO2` |
| 5 | `IO6` | 5 | `IO42` |
| 6 | `IO7` | 6 | `IO41` |
| 7 | `IO15` | 7 | `IO40` |
| 8 | `IO16` | 8 | `IO39` |
| 9 | `IO17` | 9 | `IO38` |
| 10 | `IO18` | 10 | `IO37` |
| 11 | `IO8` | 11 | `IO36` |
| 12 | `IO3` | 12 | `IO35` |
| 13 | `IO46` | 13 | `IO0` |
| 14 | `IO9` | 14 | `IO45` |
| 15 | `IO10` | 15 | `IO48` |
| 16 | `IO11` | 16 | `IO47` |
| 17 | `IO12` | 17 | `IO21` |
| 18 | `IO13` | 18 | `IO20` |
| 19 | `IO14` | 19 | `IO19` |
| 20 | `5V0` | 20 | `GND` |

Hai hàng cách nhau **25,4 mm**, bước **2,54 mm**. Board chỉ có **một** chân `GND` và **một**
chân `3V3` ra hàng, nên cả dòng về của board đi qua một chân duy nhất — không có chân mass
thứ hai để chia tải, và cũng không có chân nào để cắm nhầm.

🔬 **Bề ngang module ≈ 28 mm**, tức mép board chạy sát ngoài hai hàng chân chừng 1,3 mm. Chưa
đo bằng thước, chỉ nhìn module. Con số này quyết định chỗ trống hai bên devkit trên board đế,
nên vẽ rộng quá thì mất chỗ thật: vẽ 32 mm thì con tụ `C4` của màn không còn khe để lọt.
Chiều dài vẫn cố ý vẽ dư vì đầu USB và cụm camera nhô ra.

**Tên chân in ra phía ngoài hai hàng, không in vào giữa.** Khoảng giữa hai hàng chính là chỗ
thân devkit đậy xuống, nên chữ in ở đó chỉ đọc được tới đúng lúc cắm module vào — mà đó là lúc
người ta cần đọc.

Mốc để không lắp ngược: `3V3` và `IO43` là cặp **xa USB nhất**, `5V0` và `GND` là cặp **sát
USB**. Lỗ khoan trên board đế đối xứng nên nhìn board không bao giờ thấy ngược; chỉ lộ lúc
cắm, mà lúc ấy board đã in xong (§2.3I).

### 2.1 Chân camera OV5640 — cố định trên board (chỉ để khai báo trong code)

| Tín hiệu | GPIO | Ghi chú |
|---|---|---|
| SIOD (SCCB SDA) | **GPIO4** | Bus SCCB **riêng** của camera — không dùng chung bus I2C hệ thống |
| SIOC (SCCB SCL) | **GPIO5** | |
| VSYNC | **GPIO6** | |
| HREF | **GPIO7** | |
| XCLK | **GPIO15** | Khối LCD_CAM phát 27 MHz (OV5640 nhận 6–27 MHz); trên S3, esp32-camera không dùng LEDC cho XCLK |
| PCLK | **GPIO13** | |
| D0 / Y2 | **GPIO11** | |
| D1 / Y3 | **GPIO9** | |
| D2 / Y4 | **GPIO8** | |
| D3 / Y5 | **GPIO10** | |
| D4 / Y6 | **GPIO12** | |
| D5 / Y7 | **GPIO18** | |
| D6 / Y8 | **GPIO17** | |
| D7 / Y9 | **GPIO16** | |
| PWDN | `-1` | không nối |
| RESET | `-1` | không nối |

**Điều kiện thu — một cấu hình duy nhất cho preview, suy luận và thu dữ liệu.** Ba đường
dùng chung một cấu hình, vì model học phân bố nào thì lúc chạy phải nhận đúng phân bố đó.

| Tham số | Giá trị | Vì sao |
|---|---|---|
| Cỡ khung | HVGA 480×320 | đo trên board: cạnh mặt `≈ 47,7 / d` px với `d` mét, nên recognition còn pixel thật tới **0,42 m** (§3 lớp 2). VGA 640×480 nới lên 0,56 m nhưng gấp đôi số pixel đọc, fps tụt dưới sàn 12 của E7-T11 |
| Định dạng | RGB565 | ảnh chỉ bị nén **một lần** ở khâu crop, khớp lịch sử nén của tập train |
| XCLK | 27 MHz | 14,19 fps, đủ trên sàn 12 fps của E7-T11 |
| Frame buffer | 4, ở PSRAM, `CAMERA_GRAB_LATEST` | preview giữ một khung qua lúc blit, `ai_task` giữ một khung tới 2 s; cái thứ tư để sensor không phải chờ khung được trả (§6.3) |
| `vflip` / `hmirror` | 1 / 1 | module gắn lens phía trên đầu nối nên khung ra ngược; gương là thứ người dùng chờ đợi ở kiosk |
| Phơi sáng | **thủ công, đo vùng giữa khung** | xem dưới |
| Gain | bắt đầu 1×, `drv_camera_expose()` chỉnh trong 1×–4× để bù phần lẻ của phơi sáng | gain cao đẻ nhiễu hạt, mà nhiễu hạt chính là thứ nhánh anti-spoof đọc nhầm thành kết cấu da |
| Lọc vằn 50 Hz | `0x3C01` bit 7 = tay, `0x3C00` bit 2 = 50 Hz | tên bit lấy từ driver OV5640 của nhân Linux; ghi xong **đọc ngược lại**, lệch là `drv_camera_init` trả lỗi |

**Phơi sáng nằm thượng nguồn của ngưỡng anti-spoof, nên nó là quyết định kiến trúc chứ
không phải tham số driver.** Đo được: cùng một mặt thật, đủ sáng cho liveness 0,9999, ngược
sáng còn 0,683 — biên độ 0,32, trong khi khoảng cách từ mặt thật tới ngưỡng chỉ 0,006. AE
mặc định đo sáng **cả cảnh**, nên trần nhà sáng kéo phơi sáng xuống và dìm mặt vào bóng;
mất kết cấu da là mất đúng thứ model dùng để tách da thật khỏi ảnh in. Cơ chế ấy hỏng cả
hai chiều: nó cũng làm màn hình điện thoại cháy trắng.

Cách cài: **tắt AE/AGC của sensor**, rồi `drv_camera_expose()` tự đo. Mỗi khung nó lấy mẫu
thưa một phần tư giữa khung, quy kênh lục ra độ sáng, và lái `set_aec_value` về mức mục
tiêu. Phơi sáng đi qua `set_aec_value` của `esp32-camera`; gain ghi thẳng `0x350A`/`0x350B` vì `set_agc_gain` chỉ nhận bậc nguyên.

Vòng lặp phải **giảm chấn**: sensor mất một tới hai khung mới áp dụng giá trị mới, nên đo
mỗi khung rồi chỉnh ngay là đọc phải khung cũ và ảnh nhấp nháy sáng tối. Mỗi lần chỉnh đi
một phần tư quãng đường còn thiếu, rồi nghỉ hai khung cho sensor bắt kịp.

Cửa sổ giữa khung là xấp xỉ dùng được ngay của "đo theo hộp mặt", vì kiosk luôn có mặt ở
giữa. Khi E8 đưa detector lên board thì thay vùng lấy mẫu bằng hộp mặt thật — vòng lặp giữ
nguyên. Phơi sáng cố định cho ngưỡng bền nhất nhưng phải hiệu chỉnh lại theo từng chỗ lắp,
nên chỉ dùng nếu đo thấy cách này vẫn trôi quá biên.

Hai thanh ghi lọc vằn ràng buộc **AEC của chính sensor**, mà cấu hình này lại tắt AEC đi.
Nên chúng chỉ có tác dụng nếu sau này bật AEC trở lại; còn ở chế độ thủ công, trách nhiệm
chống nhấp nháy nằm ở bộ điều khiển của mình: thời gian phơi phải là bội số của nửa chu kỳ
lưới (10 ms ở 50 Hz), và phần lẻ bù bằng gain. `drv_camera_expose()` làm đúng việc đó: lúc
khởi động đo chu kỳ khung để suy ra độ dài một dòng, rồi chỉ đặt phơi sáng theo số nguyên nửa
chu kỳ, phần còn thiếu đưa sang gain. Thấy sọc trôi dưới đèn huỳnh quang thì chỗ soát là phép
đo chu kỳ ấy, không phải hai thanh ghi trên.

**Preview không nằm trên đường dữ liệu của model.** Model đọc thẳng khung 480×320 gốc;
màn chỉ lấy lát giữa 213×320 trải kín 320×480. Preview vì thế thấy **hẹp hơn** model, tức
ai lọt vào màn thì chắc chắn model cũng thấy — chiều an toàn. Phóng to ở đây không đụng gì
tới dữ liệu model ăn.

### 2.2 Chân CẤM dùng

| GPIO | Lý do |
|---|---|
| **33, 34, 35, 36, 37** | Octal PSRAM (N16R8) — chạm vào là chết PSRAM. Bản Octal cần thêm SPIIO4–7 và SPIDQS, không chỉ ba chân cuối |
| 26–32 | SPI Flash nội (không ra chân trên board này) |
| 19, 20 | USB D+ / D− (nạp + console USB-CDC) |
| 0, 3, 45, 46 | **Strapping** — dùng được nhưng phải theo quy tắc ở bảng dưới |

ESP32-S3 **không có** GPIO22–25. Dải chân thật là 0–21 và 26–48; đừng tính bốn số đó vào chân trống.

### 2.3 Bảng đấu nối ngoại vi

**Đọc bảng theo đúng chiều**: cột **Chân** là tên in trên **breakout của thiết bị**, cột
**Nối tới** là chân của **ESP32-S3** (hoặc của PCF8574 khi ghi rõ `P<n>`). Hai cột không
cùng một hệ số. Con VL53L1X có chân ngắt được ST đặt tên là **`GPIO1`** — đó là chân *của
sensor*, không phải `GPIO1` của ESP32, mà `GPIO1` của ESP32 là **SDA** (§2.3B). Đấu theo
cách đọc sai đó là nối ngõ ra ngắt vào đường SDA và làm chết cả bus.

#### A. LCD ST7796S 4.0" 320×480 dọc — SPI 4 dây (SPI2_HOST)

Module `KMRTM40045-SPI+CTP V1.0`, silkscreen ghi `4.0" TFT SPI 480*320`. Số điểm ảnh đúng
bằng bảng dưới tính, chỉ khác kích thước vật lý — nên nó không đụng gì tới firmware, mà đụng
tới lỗ bắt vít và vỏ máy. Header chính **14 chân một hàng**, gộp cả LCD lẫn cảm ứng; khe microSD
trên module có hàng chân riêng ở cạnh đối diện và không dùng (`RES` mượn GPIO40 vốn là `SD_DATA`).

**Nhà sản xuất không cam kết con điều khiển.** Bảng thông số của module ghi ô "驱动芯片" là
**`ILI9486 / ILI9488 / ST7796S`** — ba con, hàng nào có thì lắp con ấy. Ba con dùng chung phần
lớn tập lệnh chuẩn MIPI DCS nên vẫn lên hình với cùng một đoạn khởi tạo, nhưng **dải `0xB0`–`0xC7`
thì mỗi con một nghĩa**: `0xC0` của ST7796S là AVDD/VGH/VGL còn của ILI9486 là hai thanh ghi `VRH`,
`0xC5` của ST7796S nhận **một** tham số VCOM còn của ILI9488 nhận **bốn**. Ghi mù vào dải đó là
ghi vào một bản đồ thanh ghi có thể không phải của con đang cắm. Vì vậy `drv_lcd_init()` đọc
`RDID4` (`0xD3`) rồi in mã chip ra log boot: ST7796S trả `00 77 96`, ILI9486 trả `00 94 86`,
ILI9488 trả `00 94 88`. Đường đọc đã có sẵn — chính đường đọc dòng quét `0x45` của §2.3A.
**Đo 19/09: `panel id 007796`** — module này là ST7796S, nên bản đồ thanh ghi đang dùng là đúng.

**Giao thức đọc 4 dây chèn một bit dummy, và nó dịch mọi giá trị đọc được.** Chuỗi thô của
`RDID4` về là `00 3b cb 0f`; bỏ **đúng một bit đầu** mới ra `00 77 96`. Hệ quả nằm ở chỗ khác:
`scan_line()` đọc `0x45` cùng kiểu và **không** bỏ bit ấy, nên 16 bit nó lấy là `N15…N1` chứ
không phải `N15…N0` — con số đọc ra là **N/2**. Vậy dải `0…241` mà `SCANLINE_UNITS` chốt thực ra
là bộ đếm **`0…483`** đọc ở nửa độ phân giải, và **484 = 480 + VFP 2 + VBP 2** đúng bằng tổng số
dòng một khung khi `BPC (0xB5)` để mặc định. Ba số đo tự khớp: 41,6 ms ÷ 242 nấc = 172 µs mỗi
nấc, mỗi nấc 2 dòng thật → 86 µs mỗi dòng, 484 × 86 µs = 41,6 ms = **24,0 Hz**, đúng con số
`FRMCTR1 = 0x81 0x1F` tính ra từ công thức ở datasheet ST7796S §9.3.2. Khoá pha **không sai** vì nó chỉ cần vị trí
tương đối và đơn điệu; nhưng ai đọc `SCANLINE_UNITS` mà tưởng panel có 242 dòng thì sai gấp đôi.

**Thứ tự chân trên header**, đọc dọc hàng 14 chân:

```
VCC · GND · CS · RESET · DC · SDI · SCK · LED · SDO · NC · CTP_SDA · CTP_SCL · CTP_INT · CTP_RST
```

**Module có hàng chân thứ hai — 4 chân microSD ở cạnh ngắn đối diện**, đọc từ trái sang phải:

```
SD_CS · SD_MOSI · SD_MISO · SD_SCK
```

**Không nối đi đâu, nhưng board đế vẫn khoan đủ 4 lỗ — `J14`.** Dữ liệu bền nằm ở flash trong
(§6.1), kế hoạch không có microSD, nên bốn lỗ này **không có đường đồng nào**. Chúng làm hai
việc: cho chân SD (nếu module có hàn sẵn) **chui qua** thay vì kênh tấm màn lên, và để sau này
hàn dây vào mà không phải cắt board — đúng vai trò `J13` đang làm cho hàng P của PCF8574 (§2.3I).

Khoan mà không nối là rẻ, còn không khoan thì hết đường: lúc board in xong mới phát hiện module
có chân ở hàng đó thì phải tháo hàng chân ra khỏi module.

Nếu sau này thật sự dùng, ba trong bốn chân là **rẻ**: `SD_MOSI`, `SD_MISO`, `SD_SCK` dùng chung
SPI2 với chính tấm màn (GPIO41 / GPIO43 / GPIO42), chỉ `SD_CS` mới cần một chân riêng — mà §2.4
đã hết chân GPIO thường. Ứng viên duy nhất là **GPIO48**, chân board ghim mức thấp nên chỉ làm
ngõ ra được, mà `CS` đúng là ngõ ra; đổi lại mất đèn WS2812. Đó là thay đổi kiến trúc, đi qua
§1.2 của CLAUDE.md, không phải việc sửa lúc đi dây.

**Hàng SD nằm đối xứng với hàng 14 chân**, cùng lùi vào 1,5 mm — đo khoảng cách hai hàng được
104 mm trên tấm màn 107 mm thì chỉ còn cách đó. `J14` dùng footprint tự vẽ `BareHoles_1x04`:
bốn lỗ trần, **không vẽ đường bao in lụa**, vì chỗ ấy không có đế cắm nào và đường bao duy nhất
có nghĩa là khung tấm màn. Nó cách hai lỗ vít đầu trên **20 mm** nên không đụng, và có lệch
vài milimét cũng không sao khi chỉ dùng làm chỗ hàn dây. Chỉ khi module **có sẵn chân** ở hàng
đó thì vị trí mới phải đúng — lúc ấy đo thêm khoảng cách từ mép trái tấm màn tới chân `SD_CS`.

Đã đối chiếu với module 12/09. Board đế khoan 14 lỗ đối xứng nên lắp ngược vẫn cắm vừa, và khi
đó `VCC` rơi vào chỗ `CTP_RST` — nguồn 3V3 đổ thẳng vào ngõ ra reset của GT911. Đầu `VCC` là
đầu có chân thứ hai (`GND`) thông mạch 0 Ω với vỏ kim loại khe microSD; đầu kia chân thứ hai là
`CTP_SCL`, có trở treo nên đọc ra vài kΩ. Soi lại bằng phép đo đó mỗi lần thay module.

**Bốn lỗ bắt vít — hàng chân không phải chỗ chịu lực.** Tấm màn cắm xuống `J3` ở **một cạnh**,
cạnh đối diện thả tự do. Kiosk dựng màn đứng, nên trọng lượng tấm màn và mỗi lần người dùng ấn
lên cảm ứng đều dồn vào 14 mối hàn của hàng chân. Mối hàn chân cắm chịu nén tốt và chịu bẩy rất
kém: hỏng theo kiểu nứt chân tóc, lúc đầu chỉ chập chờn một hai chân, và trông y hệt lỗi phần mềm.

| Hạng mục | Chốt |
|---|---|
| Vít | **M3**, board đế khoan **Ø3,2 mm**. Lỗ trên tấm màn đo được **Ø3,5** — đúng cỡ thoát vít M3 |
| Trụ | Trụ đồng cái–cái **M3 × 8 mm** |
| Số lượng | **4**, bốn góc tấm màn |
| Chịu lực | Hai lỗ ở **cạnh tự do** giữ tấm màn; hai lỗ cạnh `J3` chỉ chống xoay |

Trụ **không được cao hơn** 8,5 mm là chiều cao tấm màn ngồi trên đế cắm `J3`. Cao hơn thì tấm
màn tì lên trụ và chân chưa vào hết đế — đúng cái lỗi mà bốn con vít sinh ra để chữa. Thấp hơn
một chút thì ngược lại, vít kéo tấm màn xuống và chân cắm sâu thêm, vô hại vì đế còn dư hành
trình. Nên chọn **8 mm**: 8,5 không phải chiều dài bán sẵn, còn 8 thì có ở mọi hàng ốc vít.

Bắt đế cắm xuống board trước, đặt tấm màn lên, rồi mới siết vít — siết trước là ép chân vào đế
lệch trục.

**Kích thước tấm màn: 108,04 × 61,74 mm**, theo bản vẽ cơ khí của `KMRTM40045`. Nó quyết định
luôn chiều cao board đế: 108,04 mm cộng chỗ cho hàng chữ tên chân ở **cả hai đầu** là **121 mm**
— mỗi đầu phải chừa đủ 4,3 mm cho một chuỗi như `CTP_SDA` cộng lề mép, và ở 121 mm mỗi đầu còn
**6,48 mm**. Tấm màn vì thế phủ gần trọn chiều cao board, và dải còn lại dưới mép tấm màn không
nhét vừa một con tụ nào. Vì thế tụ `C4` của màn nằm **bên trái** tấm màn, trong khe giữa devkit
và tấm màn, chân dương **thẳng hàng với chân `VCC` của `J3`** và cách nó **18,4 mm**; nó là tụ
trữ chứ không phải tụ lọc cao tần nên quãng đó chấp nhận được, còn lọc cao tần thì module màn
tự mang.

Khe đó rộng **8,39 mm** cho một thân tụ 6,3 mm. Tụ đứng yên mà mép tấm màn lấn về phía nó, nên
hai bên không hở đều: **0,98 mm** phía devkit và **0,61 mm** phía tấm màn — và để có được
chừng đó thì devkit phải dịch sang trái 2 mm. Đường bao của devkit vì thế chỉ còn cách mép trái
board 1,75 mm, nhưng đường bao đó **cố ý vẽ rộng hơn thân thật** (§2.6 không có datasheet cho
board này), nên mép thật của module vẫn cách mép board khoảng 4 mm.

**Kính không nằm giữa PCB, và chỗ dôi ra là chỗ để hàng chân với lỗ vít.** Vùng hiển thị ghi
trên bản vẽ là **83,52 × 55,68 mm**, nên so với PCB 108,04 × 61,74:

| Chiều | PCB | Kính | Dôi mỗi bên |
|---|---|---|---|
| Rộng | 61,74 | 55,68 | **3,03 mm** |
| Dài | 108,04 | 83,52 | **12,26 mm** |

Hai con số đó ràng buộc thiết kế theo hai hướng ngược nhau. Cạnh dài chỉ dôi **3,03 mm** nên
**không khoan được lỗ vít ở giữa hai cạnh dài** — lỗ Ø3,5 cần nhiều hơn thế. Cạnh ngắn dôi
**12,26 mm**, đủ rộng cho cả hàng chân lẫn hai lỗ vít, và đó là lý do bốn lỗ đặt ở **bốn góc**:
góc là chỗ duy nhất có vật liệu.

Cùng con số đó chặn khoảng lùi của hàng chân ≤ **12,26 mm** — hàng chân phải nằm trong dải dôi,
không thể chui xuống dưới kính. Kính **không cân giữa theo cạnh dài**: đầu mang hàng 14 chân dôi
nhiều hơn đầu kia, nên 12,26 mm là số cân giữa chứ không phải số đo của từng đầu.

**Hàng chân nằm ngang hàng với hai lỗ vít đầu dưới**, nhích về phía mép khoảng **1 mm** (nhìn
trên module 12/09). Nhờ đó hai khoảng lùi không còn độc lập: đo lỗ là biết luôn hàng chân, nên
`LCD_HEADER_INSET` suy ra từ `LCD_HOLE_INSET` chứ không khai riêng. `J3` tụt xuống `y = 107,5`
cho mép xa của tấm màn không tràn khỏi mép trên board, và hàng chữ tên chân của nó rơi **ngay
dưới** mép tấm màn — tức là vẫn đọc được sau khi lắp màn, không bị che.

**Bốn lỗ vít đã có số đo (12/09).** Vít M3 qua lỗ Ø3,5 của tấm màn rồi qua lỗ Ø3,2 của board đế
chỉ xê dịch được **0,35 mm**, nên đây từng là con số duy nhất chặn đường gửi xưởng. Đo **tâm lỗ
tới tâm lỗ** chứ không đo tới mép tấm — mép tấm rồi suy ra thì dễ nhầm chỗ đặt thước. Khai ở đầu
`hardware/gen/gen_pcb.py`, sửa xong sinh lại là bốn lỗ lẫn `J3` tự dịch theo:

| Hằng số | Đang đặt | Nguồn |
|---|---|---|
| `LCD_PANEL` | **61,74 × 108,04 mm** | Bản vẽ cơ khí `KMRTM40045` |
| `LCD_HOLE_PITCH` | **55,0 × 102,0 mm** | Đo tâm–tâm trên tấm màn 12/09 |
| `LCD_HOLE_INSET` | 3,37 / 3,02 mm | Suy ra: `(61,74 − 55)/2` và `(108,04 − 102)/2` — **hai chiều không bằng nhau** |
| `LCD_HEADER_DROP` | 1,0 mm | Hàng chân thấp hơn hàng lỗ bao nhiêu, nhìn trên module |
| `LCD_HEADER_INSET` | 2,02 mm | Suy ra: `LCD_HOLE_INSET dọc − LCD_HEADER_DROP` |

**Ba phép đo tự kiểm chéo nhau.** Khoảng cách giữa hàng 14 chân và hàng 4 chân microSD đo được
**104 mm**; từ chuỗi trên mà suy thì phải là `108,04 − 2,02 − 2,02 = 104,00`. Khớp. Bản vẽ ghi
tâm lỗ lùi vào **3,00 mm** theo cạnh dài và **3,42 mm** theo cạnh ngắn, cho `108,04 − 2 × 3,00 =
102,04` và `61,74 − 2 × 3,42 = 54,90` — lệch bước đo tâm–tâm **0,04** và **0,10 mm**, đều nhỏ hơn
0,35 mm mà vít M3 còn xê dịch được trong lỗ Ø3,5. Nếu lúc đo lỗ mà kẹp thước theo mép ngoài thay
vì tâm–tâm thì chuỗi ấy cho ra **100,5 mm**, lệch hẳn — nên phép đo thứ hai chốt luôn rằng phép
thứ nhất đọc đúng cách.

**Sửa `LCD_PANEL` không dịch một lỗ khoan nào.** Bốn lỗ và hai hàng chân neo vào bước đo tâm–tâm
với khoảng cách hai hàng, cả hai đều đo thẳng trên module; `LCD_PANEL` chỉ nuôi hình chữ nhật
đứt nét của tấm màn và các phép kiểm chồng lấn. Toạ độ sinh ra giữ nguyên `H1`…`H4` ở
(44,55 / 99,55) × (9,50 / 111,50) và `J14` ở `y = 8,50`; thứ duy nhất đổi là mép tấm màn nhích
ra **0,37 mm** mỗi bên cạnh dài và **0,52 mm** mỗi đầu cạnh ngắn.

⚠️ Theo chiều dọc, lỗ Ø3,5 thụt vào 2,50 mm nên chỉ còn **0,75 mm vật liệu** tới mép tấm màn.
Siết vừa tay; siết mạnh là nứt mép.

| Chân LCD | GPIO | Vai trò | Lưu ý |
|---|---|---|---|
| VCC | **`+3V3_LCD`** | Rail riêng | **Không lấy `+3V3` của devkit**: dãy LED đèn nền không có gì ổn áp nên độ sáng bám thẳng theo rail, mà rail ấy còn nuôi lõi 240 MHz với PSRAM 80 MHz. **Cũng không nuôi 5 V**: trở treo `CTP_SCL` của module lấy điện từ chính `VCC` (§2.5 luật 8, 9) |
| GND | GND | | |
| SCL / SCK | **GPIO42** | SPI CLK | **80 MHz** — ở 40 MHz một khung 307 KB mất 61 ms, màn hiện hai khoảnh khắc cùng lúc và mặt di chuyển thấy rõ vạch |
| SDA / MOSI | **GPIO41** | SPI MOSI | |
| SDO / MISO | **GPIO43** | Đọc thanh ghi panel | Khoá pha đọc `GET_SCANLINE`, chẩn đoán đọc `RDDPM`/`RDDSDR`/`RDID4` (xem dưới). Đọc **16 MHz**: trên board đế mọi mức 1–10 MHz đều đọc sai, 13,3 MHz đúng ~90 %, 16 MHz đúng 99 %. 16 MHz vượt chu kỳ đọc 150 ns của datasheet (≤ 6,6 MHz), nhưng không mức nào trong dải ấy đọc đúng |
| CS | **GPIO47** | Chip select | |
| DC / RS | **GPIO39** | Data / Command | Chân thường. Không đặt trên GPIO45: board LCD hay có pull-up ở DC, mà GPIO45 là strapping VDD_SPI — kéo lên lúc reset là chọn flash 1.8 V và board không boot |
| RES | **GPIO40** | Reset panel | (nguyên là SD_DATA — trống vì không dùng microSD) |
| BLK | **GPIO21** | Backlight | LEDC PWM 5 kHz. Nếu backlight > 40 mA → qua MOSFET N (AO3400) |

**Khoá pha để preview không bị xé hình.** Panel quét lại bộ nhớ ảnh của nó theo nhịp riêng,
không đồng bộ với lúc firmware ghi. Đo trên board: một khung 320×480 RGB565 (307 KB) mất
**31,7 ms** để ghi ở 80 MHz, còn chu kỳ quét mặc định là **17,5 ms** — nên trong lúc ghi,
tia quét lướt qua vùng đang ghi ~1,8 lần và mỗi lần để lại một vết cắt ngang giữa phần khung
mới và phần khung cũ. Mặt người di chuyển thấy rõ. Khấc **chỉ nhìn thấy được khi ảnh chuyển
động nhanh**: cảnh đứng yên thì khung rách trông y hệt khung lành, nên nghiệm thu phải vuốt tay
trước ống kính chứ không phải nhìn màn tĩnh.

Điều kiện để hết hẳn: **con trỏ ghi phải chạy trước tia quét trọn cả khung**. Cần hai thứ:

| Điều kiện | Cách đạt |
|---|---|
| Chu kỳ quét **dài hơn** thời gian ghi | `FRMCTR1 (0xB1) = 0x81 0x1F` → **42,98 ms** đo được (23,26 Hz) |
| Bắt đầu ghi khi tia quét còn cách vạch cuộn vòng một quãng **có sàn và có trần** | Đọc `GET_SCANLINE (0x45)` qua `SDO` mỗi 1 ms, thấy bộ đếm vào đoạn **160…200** thì ghi |

Bộ đếm của `0x45` chạy **0…241** đều đặn 172 µs mỗi đơn vị (dump 240 lần đọc liên tiếp,
18/09), tức mỗi đơn vị bằng 2 dòng vật lý và trọn một vòng là 41,6 ms. Bắt đầu ở đoạn cuối chứ
không đợi đúng lúc cuộn vòng: con trỏ ghi xuất phát từ dòng 0 trong khi tia quét còn đang quét
nốt phần dưới, nên có **quãng chạy đà** trước khi bị đuổi.

**Cửa sổ phải có trần, không chỉ có sàn.** Một ngưỡng đơn "từ 220 trở lên" chấp nhận cả giá trị
241, mà ở đó quãng chạy đà chỉ còn **0,17 ms** — gần như không có. Khung nào rơi đúng mép ấy thì
chỉ cần lượt vẽ chậm hơn thường vài ms là bị vượt, và đó là lý do khấc quay lại từng đợt trong
vài giây đầu sau khi bật nguồn, lúc Wi-Fi bắt tay và SNTP chỉnh giờ còn đang chiếm lõi 0.

Gọi `H` là quãng chạy đà, `T` là thời gian ghi trọn khung. Tia quét đi 11,54 dòng/ms. Ngòi ghi bị
đuổi kịp ở dòng `R = H / (T/480 − 1/11,54)`; hết khấc khi `R > 480`. Bảng dưới là hệ quả trực tiếp:

| Bộ đếm lúc bắt đầu | `H` | `T` chậm nhất còn an toàn |
|---|---|---|
| 241 | 0,17 ms | 41,7 ms |
| 220 | 3,8 ms | 44 ms |
| 200 | 7,2 ms | 47 ms |
| 160 | 14,1 ms | 53 ms |

Nên cửa sổ là **160…200**: sàn 160 giữ độ rộng cửa sổ (41 đơn vị, 7,1 ms) **rộng hơn** đoạn
220…241 cũ nên thời gian chờ trung bình **ngắn hơn**, còn trần 200 bảo đảm mọi khung đều có ít
nhất 7,2 ms chạy đà. Thời gian ghi đo được là 33–36 ms, đỉnh 40 ms, nên biên đi từ 2 ms lên
**11 ms** mà không giảm một điểm ảnh nào và không đổi tốc độ khung.

Đọc `0x45` không được thì **đọc lại tối đa 4 lần** rồi mới ghi như không có khoá pha. Lần đọc đầu
ngay sau một lượt ghi panel luôn trả giá trị ngoài dải, và bỏ cuộc ngay lần đầu làm **49 % số
khung** ghi lệch nhịp trong im lặng (đo 18/09, 616/1.260 khung). Một khung bị xé vẫn tốt hơn một
preview đứng hình, nhưng chỉ sau khi đã thử lại.

**Khoá pha áp cho cả hai đường vẽ, không riêng đường preview.** Màn phủ kín đi qua
`drv_lcd_paint` chứ không qua `drv_lcd_blit_frame`, mà nó cũng ghi trọn 320×480 và cũng mất
~31 ms. Ngòi ghi chạy 15,5 dòng/ms còn tia quét 11,6 dòng/ms, nhanh hơn **1,33 lần**, nên mỗi
lượt vẽ lại **cắt ngang màn đúng một lần** nếu không chờ pha. Một lượt thì không ai thấy; chạm
dồn dập trên màn `Cài đặt` thì mỗi lần chạm đẻ hai lượt vẽ lại (ấn và nhả), **chạm 5 lần/giây là
10 vết cắt mỗi giây** và chữ trông như nhấp nháy. Giá của việc chờ là ~16 ms mỗi lượt vẽ lại, mà
màn phủ kín chỉ vẽ khi có sự kiện chứ không vẽ 14 lần/giây, nên không mất gì.

**Hai khoang overlay là một lỗi riêng, và nó mới là thứ làm chữ nháy lúc chạm.** `cam_task` cầm
con trỏ overlay suốt một lượt blit ~50 ms, còn `ui_task` thì **xoá** khoang trước khi vẽ lại. Với
hai khoang, chỉ cần `ui_task` publish **một** lượt trong khi blit đang chạy là nhịp sau nó quay về
xoá đúng khoang người đọc đang đọc. Đo 19/09 bằng bộ đếm thế hệ từng khoang, trong lúc chạm
**457 lần** trên màn preview: **156/660 khung = 23,6 %** đọc trúng khoang đang bị xoá, tức ~3,3
khung hỏng mỗi giây ở 14 fps.

Phép đếm đầu tiên chấm **0/720** vì nó đếm nhầm thứ: nó hỏi "có hai lượt publish trong một blit
không", mà hỏng xảy ra ngay ở **lượt xoá tiếp theo sau lượt publish thứ nhất**, lúc bộ đếm publish
mới bằng 1. Bài học: đếm đúng cái sự kiện gây hỏng, đừng đếm một thứ tương quan với nó.

**Cách chữa không tốn thêm byte PSRAM nào** — không thêm khoang thứ ba, vì mỗi khoang là một
canvas 153.600 ô và sổ PSRAM chỉ còn 7,7 KB. `cam_task` **giữ chỗ** khoang nó đang đọc;
`ui_task` chỉ vẽ vào khoang **không phải khoang đang hiện trên kính và cũng không phải khoang
đang bị giữ**, không còn khoang nào rảnh thì **bỏ nhịp đó và giữ `s_dirty`**. Giao diện vốn không
hiện nổi quá một overlay mỗi lượt blit, nên publish nhanh hơn người tiêu thụ chỉ là vừa phí vừa
hỏng; trần nhịp cập nhật tụt về đúng nhịp blit ~14 lần/giây. Trần ấy chỉ áp cho màn **có video**:
màn phủ kín không có khung camera nào để chờ, nên `cam_task` vẽ nó ngay khi `ui_kiosk` publish
một overlay mới (§4.5.5h), và trần của nó là thời gian vẽ một lượt chứ không phải nhịp camera.

**"Màn có phủ kín không" là một cờ riêng, không phải một trường trong khoang.** Bốn task không
giữ chỗ gọi `rest_level()`, nên nó đọc cờ do `publish()` đặt chứ không đọc trường `opaque`
**trong khoang overlay**, và không task nào phải chạm vào bộ nhớ khoang để biết. Cùng nguyên tắc: **thứ nhiều task cùng hỏi thì đừng để nó nằm
trong vùng nhớ đang được ghi lại.**

Nghiệm thu 19/09: **490 lần chạm trải khắp preview, `Menu` và `Cài đặt`, 0/840 khung
hỏng** (không giữ chỗ thì 23,6 %), fps 12,9–14,2 không đổi, không dòng lỗi nào.

**Đọc thanh ghi qua `esp_lcd` cần một điều `esp_lcd` không nói ra.** Sau mỗi giao dịch của
nó, `esp_lcd_panel_io_spi` **tắt driver ngõ ra của chân DC** (`post_cb` gọi
`gpio_ll_output_disable`) và chỉ bật lại trong `pre_cb` của giao dịch kế. Một lệnh đọc gửi
bằng thiết bị SPI khác trên cùng bus mà chỉ `gpio_set_level(DC, 0)` sẽ **không kéo được
chân xuống** — DC thả nổi lên mức cao theo điện trở kéo của module, panel coi lệnh là dữ liệu
và im lặng. `drv_lcd` vì thế bật lại ngõ ra DC trước mỗi lần đọc, và tự sở hữu chân CS (giao
`cs_gpio_num = NC` cho `esp_lcd`) để nhấp được một khung CS riêng cho lệnh đọc — panel đếm
clock từ cạnh xuống của CS, lệnh đọc không có khung riêng sẽ rơi vào giữa khung pixel.

**Vì sao lấy 23,26 Hz mà không lấy mức nhanh hơn.** Quét cả dải thanh ghi thì `0x81 0x10`
cho 33,18 ms (30,13 Hz), chỉ hơn thời gian ghi 4,8%. Hai lý do bỏ nó: phép đo chu kỳ quét
chỉ chính xác ~15% (cùng một giá trị thanh ghi đo hai lần ra 37,3 ms và 43,0 ms), và §5.1 đã
đo preview chạy song song với AI thì chậm đi **16,6%** — blit sẽ thành ~37 ms khi `ai_task`
chạy, lúc đó mức 30 Hz hết biên còn mức 23,26 Hz vẫn dư 14%.

**`drv_lcd` chỉ ghi đúng một thanh ghi của panel: `FRMCTR1 (0xB1)`.** VCOM `0xC5` và kiểu đảo
cực `0xB4` để nguyên như thư viện `esp_lcd_st7796` cài, vì **không phép đo nào đứng vững sau lưng
việc đổi chúng**: quét `0xC5` cả dải `0x00`–`0x3C`, 16 bậc, trên nền trắng cho kết quả **phẳng**
(bảng vùng đã loại ở dưới), còn nhấp nháy thì hoá ra là của **đèn nền** chứ không của tấm kính —
cho panel ngủ hẳn mà dãy LED vẫn sáng thì nó vẫn nháy.

Lần đo 11/09 từng chấm bằng mắt rằng `0x2C`–`0x34` êm còn column inversion làm dải trắng êm;
cả hai kết quả ấy **không lặp lại được** ở lần nghiệm thu 18/09 với cùng cách đo và cùng module.
Bài học ghi lại vì nó tái diễn được: **chấm bằng mắt trên một hiện tượng có nguyên nhân khác
đang chi phối thì cho ra tương quan giả**, và một thanh ghi ghi theo tương quan giả là một thanh
ghi không ai giải thích được về sau.

**Nghiệm thu 18/09 lật lại kết luận trên: VCOM vô can.** Quét lại cả dải `0x00`–`0x3C`, 16 bậc,
bấm tay từng bậc trên nền trắng — **gần như không đổi gì**, nên `0x30` của 11/09 là trùng hợp chứ
không phải nhân quả. Hai quan sát mới cắt gọn bài toán: nhấp nháy thấy rõ **trên màn `Menu`**, mà
màn ấy là lớp phủ kín nên `cam_task` vẽ đúng một lần rồi thôi — lúc nó rung, **không một byte nào
đi trên SPI**, loại sạch camera, khấc hình và khoá pha. Và nó **nặng hơn khi quét nhanh hơn**,
tức ngược hẳn với cơ chế "nạp lại thưa quá" ở đoạn trên.

Datasheet ST7796S §9.3.9–9.3.11 chỉ đúng chỗ. **`PWR3 (0xC2)`**: `D3-D2 = SOP[1:0]` là *source
driving current level*, `D1-D0 = GOP[1:0]` là *gamma driving current*, thang `00` không chạy,
`01` thấp, `10` vừa, `11` cao. Thư viện cài `0xA7`, nibble thấp `0111` → **SOP = Low**, tức dòng
lái cột ở mức thấp nhất khác không. Đó chính là dòng nạp điện dung điểm ảnh trong từng dòng quét,
nên quét nhanh hơn thì thời gian nạp ngắn hơn và điểm ảnh không tới đủ áp — sáng tối theo nhịp,
không đụng gì tới VCOM. **`PWR2 (0xC1)`** cùng chiều: `VRH[6:0]` đặt GVDD, thư viện cài `0x06` =
**3,85 V** trong khi mặc định của chính con chip là `0x13` = **4,50 V**, tức biên độ lái cột cũng
bị hạ. `PWR1 (0xC0)` đặt VGH/VGL và AVDD thì không ai ghi, để nguyên mặc định — nó không dính tới
thời gian nạp.

**Thử hết bốn nút ấy 18/09 và không nút nào ăn thua.** Bảng dưới là toàn bộ vùng đã loại, ghi lại
để không ai đi lại:

| Đổi gì | Từ → tới | Kết quả |
|---|---|---|
| VCOM `0xC5` | quét cả dải `0x00`–`0x3C`, 16 bậc | không đổi |
| Dòng lái cột `0xC2` | `0xA7` (SOP Low) → `0xAF` (SOP High) | không đổi |
| Tần số quét `0xB1` | 24 Hz → bỏ hẳn lệnh, về mặc định ~60 Hz | không đổi |
| Độ sáng đèn nền | 100 % → 70 → 40 → 20 → 10 → 5 % | **mức nào cũng nháy** |
| Băm xung đèn nền | LEDC 5 kHz → **kéo thẳng chân lên cao, DC phẳng** | **vẫn nháy** |
| Trạng thái nguồn `0x0A` | 30.000 lượt đọc nền trắng, 30.000 nền đen | `BSTON = 1` mọi lượt |
| Tự kiểm `0x0F` | 30.000 lượt mỗi nền | `D7 D6 = 1 1`, `D0 = 0`, **không đổi lượt nào** |

**Chính panel khai là nó khoẻ, và khai giống hệt nhau ở trắng lẫn đen (19/09).** `RDDPM (0x0A)`
trả `BSTON = 1` — bơm điện tích đang chạy — cùng `SLPOUT`, `NORON`, `DISON` đều bật, suốt 60.000
lượt đọc. `RDDSDR (0x0F)` trả `D7 = 1` nạp thanh ghi đạt, `D6 = 1` chức năng đạt, `D0 = 0`
checksum khớp, **không lệch một lượt nào** trong 30.000 lượt mỗi nền. Nếu rail sập dưới tải nền
trắng thì hai thanh ghi này phải động đậy. Chúng không. Giả thuyết "bơm điện tích đói dòng" vì
thế **không có bằng chứng**, và đường "cấp nguồn riêng" cũng mất phần lớn cơ sở.

Hai con số nữa chốt lại vùng đã loại. **Thư viện `esp_lcd_st7796` không ghi `0xB1`** — bảng khởi
tạo của nó chỉ có `0xf0/0xb4/0xb7/0xe8/0xc1/0xc2/0xc5/0xe0/0xe1`. Nên phép thử "bỏ lệnh `0xB1`"
đúng là thả panel về mặc định **60,1 Hz** thật, không phải âm tính giả; nhịp quét vô can. Và
`PWR1 (0xC0)` mặc định `0x80` đọc theo bảng bit ở datasheet ST7796S §9.3.9 là `AVDDS = 2` → **AVDD 6,60 V**, trong
khi `GVDD = 3,85 + 1,50 = 5,35 V`, tức còn **1,25 V** biên — không phải sát trần. Nấc duy nhất
còn lại là `AVDDS = 3` → 6,80 V, mua thêm 0,2 V.

**Xung đọc phải nhanh hơn datasheet cho phép, và ngưỡng ấy đi theo đường dây.** `RDID4 (0xD3)`
là hằng số trong silicon nên nó là thước của đường đọc: lượt nào không ra `00 77 96` là lượt sai.
Ca `which read clock and input delay bring the chip id back whole` của app `drv_lcd/test_apps/panel`
quét 10 mức xung × 5 mức `input_delay_ns` (0–100 ns), mỗi ô 2.000 lượt đọc. Trên board đế:

| Xin | Driver sinh thật | Giá trị trội | Đúng |
|---|---|---|---|
| 1 MHz | 1.000 kHz | `ffffffff` | 0 %, không có dữ liệu |
| 2–4 MHz | 2.000–4.000 kHz | `007fdf7f` | 0 % |
| 6–8 MHz | 6.153–8.000 kHz | `007fdf3f` | 0 % |
| 10 MHz | 10.000 kHz | `007fdf1f` | 0 % |
| 13,3 MHz | 13.333 kHz | `003bcb0f` | 89–92 % |
| **16 MHz** | **16.000 kHz** | **`003bcb0f`** | **99 %** ở trễ 0–50 ns |
| 20 MHz | 20.000 kHz | `003bcb03` | 86–92 % |

Dưới 13 MHz chuỗi đọc về đúng bằng `thật OR (thật << 1)`: dữ liệu của panel tới được chân, nhưng
một bit 0 đứng trước bit 1 thì đọc thành 1, và xung càng chậm càng nhiều số 1 (1 MHz ra toàn 1).
Tức mức thấp của SDO không giữ được lâu bằng một nhịp đọc chậm. Trễ lấy mẫu không cứu được mức
nào dưới 13 MHz; ở 13–20 MHz, trễ 75–100 ns làm mất luôn bit dummy (`0077961f`), mà `read_reg()`
bỏ đúng một bit, nên trễ giữ ở 0. 🔬 Vì sao SDO mất mức thấp thì chưa đo; cùng module trên dây
breadboard đọc đúng từ 4 MHz, nên ngưỡng đi theo đường dây chứ không theo panel. Đổi cách đấu SDO
thì chạy lại ca quét này trước khi tin khoá pha.

`APP_LCD_READ_HZ` để **16 MHz**, vượt chu kỳ đọc 150 ns của datasheet (≤ 6,6 MHz) vì không mức
nào trong dải ấy đọc đúng. Đường đọc chỉ phục vụ khoá pha và chẩn đoán, không đường ghi nào đi
qua nó. `SCANLINE_RETRIES` bằng 4: với 1 % lượt sai, khoá pha chỉ bỏ cuộc khi năm lần đọc liền
đều trượt.

**Dao động nội của panel phẳng, nên nguồn không phải thủ phạm.** Bộ đếm dòng chạy bằng dao động
nội của ST7796S mà tần số dao động thì ăn theo điện áp, nên bấm giờ chu kỳ khung là đo gián tiếp
được nguồn — và phép này không cần giải mã bit nào, chỉ cần thấy bộ đếm vòng về 0. Đo 200 khung
mỗi nền, bỏ các lượt lỡ nhịp do task bị chen: nền trắng **42.566 µs**, dao động **91 µs (0,21 %)**;
nền đen **42.876 µs**, dao động **119 µs (0,28 %)**. Nếu rail sụt rồi hồi theo một nhịp mắt nhìn
thấy được thì chu kỳ khung phải nhảy theo đúng nhịp ấy. Nó phẳng tới 0,2 %. Cộng với `BSTON` và
`RDDSDR` đứng yên, **ba phép đọc độc lập đều nói nguồn không bị điều biến**. Chênh 0,73 % giữa
trắng và đen là ổn định và ngược chiều với giả thuyết sụt áp (trắng **nhanh** hơn), nên nó không
phải cơ chế nhấp nháy.

Phép thử cuối là phép quyết định: nền trắng tĩnh, **không một byte nào đi trên SPI**, đèn nền là
một mức **DC phẳng không băm xung** — mà vẫn nhấp nháy. Ở trạng thái đó **không còn thứ gì trong
firmware đang điều biến cái gì cả**. Nên nguyên nhân nằm ngoài phần mềm, và mọi thanh ghi phía
trên đều là chữa nhầm bệnh.

**Chốt 19/09: nhấp nháy là của đèn nền, không phải của tấm kính.** Cho panel ngủ hẳn bằng
`DISPOFF` + `SLPIN` mà vẫn giữ chân đèn nền ở mức cao, không băm xung. `RDDPM` đọc về xác nhận
panel đã xuống thật: `BSTON = 0` bơm điện tích tắt, `SLPOUT = 0`, `DISON = 0`. Tấm này là loại
**normally white** nên cắt hết điện lái thì kính trong suốt và màn sáng trắng — trong module lúc
ấy **chỉ còn dãy LED hoạt động**. Chủ repo nhìn: **vẫn nháy**. Vậy mọi thanh ghi của ST7796S đều
vô can, và cả vùng đã loại ở bảng trên là loại đúng nhưng loại nhầm hệ thống.

**Vì sao đi lạc cả ngày.** Quan sát "nền trắng nháy, màn `Menu` tối thì đỡ" đã bị dùng làm bằng
chứng rằng nội dung màn hình dính líu, tức là phía kính. Nó không chứng minh được điều đó: đèn
nền sáng như nhau ở cả hai nền, chỉ có lớp kính chắn bớt. Đèn nền phập phồng 5 % thì nền trắng
cho lọt ~100 % và mắt thấy đủ 5 %, nền tối cho lọt ~10 % và mắt thấy 0,5 %. **Một lỗi đèn nền và
một lỗi kính nhìn từ ngoài giống hệt nhau qua phép so đó.**

**Và vì sao panel đo ra sạch.** ST7796S tự ổn áp các rail của nó bằng bơm điện tích nội, nên
gợn trên `VCC` không lọt vào `BSTON`, `RDDSDR` hay dao động nội. Dãy LED thì **không có gì ổn áp
cả** — nó mắc qua điện trở, nên độ sáng bám thẳng theo `VCC`. Hai hệ thống dùng chung một chân
nguồn nhưng một bên miễn nhiễm còn một bên thì không, và đó là lý do ba phép đọc trong chip đều
phẳng trong khi mắt vẫn thấy nháy.

**Vùng còn lại đúng bằng đường đèn nền:** GPIO21 → chân `LED` của module → `Q1` với `R4`/`R5` →
dãy LED → đất, cộng với `VCC` nuôi dãy ấy.

**Nghiệm thu trên bàn 19/09: đổi `VCC` sang một nguồn khác thì hết nháy.** Chủ repo cấp 5 V lấy
ở chân khác của devkit — tức vẫn cùng cổng USB và cùng đất, chỉ khác chỗ là nó **không đi qua con
ổn áp 3,3 V đang nuôi lõi với PSRAM**. Nền tĩnh thì sạch hẳn. Chạy full app thì nháy quay lại,
vì lúc đó camera, Wi-Fi và ba model kéo `VBUS` lẫn đất cùng lắc. Hai quan sát ấy chốt cơ chế:
**gợn trên rail nuôi dãy LED**, không phải tấm kính. Board đế vì thế đổi theo §2.5 luật 8 — rail
`+3V3_LCD` riêng do `U2` cấp, đất tấm màn đóng lại ngay tại chân đất `U2`.

**Chỗ phải soi tiếp là điện, theo thứ tự này:**

1. **Chân `BLK` có đi qua MOSFET không, hay nối thẳng vào GPIO21?** §2.3A đã viết sẵn điều kiện:
   *"nếu backlight > 40 mA → qua MOSFET N (AO3400)"*. Nối thẳng thì chính chân ESP là nguồn dòng
   cho dãy LED, và nó sụt áp — nháy ở **mọi** mức duty, kể cả DC, đúng như đo được.
2. **Đường nguồn và đất của module.** `TASKS.md` E7-T16 đã ghi bench này **phạm luật 1, 2 và 3 của
   bảng mass §2.5**. Cấp riêng cho module và cho đất về thẳng domino.
3. **Tụ lọc ngay tại module — đã có và đã loại.** §2.5 bắt sẵn **100 µF gần LCD**, bench đã cắm,
   và vẫn nháy. Nên tụ trữ không phải chỗ thiếu.
4. **Đuôi cáp.** Cùng ngày đã một lần gây nửa panel tối hơn nửa kia. Độ phân giải, số màu và fps của ảnh **không đổi** — 23,26 Hz là nhịp
làm mới của panel, không phải nhịp đổi nội dung (camera quyết định, 14,19 fps).

**Đã thử và loại: giữ 57 Hz gốc bằng cách đổi cửa sổ pha.** Trên giấy còn một cách không phải
quét chậm: bắt đầu ghi **ngay sau khi tia vừa qua đỉnh** thay vì trước lúc về đỉnh. Tia nhanh hơn
con trỏ ghi 1,8× nên chạy trước suốt vòng đầu (hiện toàn khung cũ), quay lại đỉnh ở 17,5 ms và chỉ
đuổi kịp con trỏ ghi ở `T_s·T_w/(T_w−T_s)` = 39,1 ms, sau khi ghi đã xong ở 31,7 ms — điều kiện
chung là `T_w < 2·T_s` (31,7 < 35 ms ✓). Đo 11/09 với cửa sổ bộ đếm 0…24: **khấc quay lại**. Biên
3,3 ms trên giấy không sống được với đường nạp bounce buffer 30 KB (DMA 3,07 ms mỗi buffer, CPU
phải kịp đổ đầy buffer kia), nên mọi lần trễ vài ms là tia đuổi kịp ở đáy màn. Cách này chỉ dùng
lại được nếu vùng preview nhỏ đi (320×360 → `T_w` 23,8 ms, biên 11 ms) — quyết định của `ui_kiosk`
(E10), không phải của driver.

#### B. Bus I2C hệ thống (I2C_NUM_0, 400 kHz)

| Tín hiệu | GPIO | Ghi chú |
|---|---|---|
| SDA | **GPIO1** | Chính là chân QWIIC trên board |
| SCL | **GPIO2** | |
| Pull-up | 4,7 kΩ lên 3V3 | **Đo trên board này**: SCL đã có trở treo của module cảm ứng, SDA không có nên dùng một trở ngoài |

**Mỗi đường đúng một trở treo trên toàn bus**, tháo trở của các board thêm vào sau. Pull-up
nội ~45 kΩ của chip **để tắt** (`enable_internal_pullup = false`): bật lên thì bus chạy được
mà không cần trở ngoài, nhưng 45 kΩ trên điện dung breadboard cho sườn lên chậm, mà GT911 và
VL53L1X cùng chia bus này. Sàn của trở treo ở 3,3 V là ~1 kΩ, suy từ `Vol` 0,4 V ở dòng nhận
3 mA: cắm thêm một module tự mang trở treo thì mỗi đường còn ~2,35 kΩ, vẫn trong khoảng chạy
được; xuống dưới 1,5 kΩ mới phải tháo bớt. Trạng thái từng chân đọc bằng
`bsp_board/test_apps/buses` — app đo riêng từng đường, không suy từ cả cặp.

| Thiết bị | Địa chỉ |
|---|---|
| GT911 (touch) | `0x5D` (mặc định) hoặc `0x14` |
| VL53L1X (ToF) | `0x29` |
| PCF8574 (I/O expander) | `0x20` (A2A1A0 = GND GND GND) |
| DS3231 (RTC) | `0x68` |
| AT24C32 trên module RTC — **không dùng** | `0x57` (bản clone `0x50`) |

**`bsp_board_init()` phải chờ bus trả lời, không được trả về ngay sau khi tạo bus.**
`i2c_new_master_bus()` thành công không có nghĩa bus chở được giao dịch: thiết bị cần thời
gian sau khi ESP32 boot. Đo trên board:

| Mốc | t+ |
|---|---|
| `bsp_board_init()` xong nếu không chờ | **4 ms** |
| PCF8574 `0x20` ACK lần đầu | **5 ms** |
| VL53L1X `0x29` ACK lần đầu | **17 ms** |

**Quét cả bus với đủ thiết bị, 12/09** — `bsp_board/test_apps/buses`, 7/7 case PASS ở 400 kHz:

| Địa chỉ | Ai |
|---|---|
| `0x14` | GT911 — **không phải `0x5D`**, xem dưới |
| `0x20` | PCF8574 |
| `0x29` | VL53L1X |
| `0x57` | AT24C32 trên module RTC, không dùng |
| `0x68` | DS3231 |

Đúng năm con phải có và không con nào thừa, nên **SDA không bị chập** — nếu chập thì mọi địa
chỉ đều "trả lời" và phép đếm của test bắt được. Trở treo 4,7 kΩ đủ cho sườn lên ở 400 kHz với
cả năm con trên dây breadboard, mà dây breadboard dài hơn đồng trên board đế nhiều.

GT911 trả lời ở **`0x14`** chứ không phải `0x5D` mặc định: app này không chạy trình tự reset của
`drv_touch`, nên địa chỉ do cuộc đua lúc cấp nguồn quyết định — đúng như cảnh báo ở §2.3C. Đây là
bằng chứng đo được rằng trình tự đó bắt buộc, không phải tuỳ chọn.

Log ghi `i2c ready after 0 ms` vì đây là **reset**, ngoại vi vẫn đang có điện từ trước. Mốc 5 ms
và 17 ms ở bảng trên chỉ hiện ra lúc **cấp nguồn lần đầu** (§2.3B).

Ở t+4 ms **không con nào trả lời**, trong khi SDA và SCL đều đã idle mức 1 — nên đây không
phải thiếu pull-up mà là cuộc đua vài millisecond. Driver nào chạm bus ngay sau
`bsp_board_init()` thì NACK; driver nào chậm vài ms thì chạy, nên lỗi đổi mặt theo từng lần
sửa code và trông như ngẫu nhiên. **Reset chip không tái hiện được** vì ngoại vi vẫn đang có
điện và đã sẵn sàng từ trước — chỉ lần cấp điện đầu mới lộ, tức đúng lúc người dùng cắm máy
lần đầu. Bảng này chỉ có hai thiết bị: mốc của GT911 không dùng được vì phép đo cũ chạy lúc
đầu cắm cảm ứng còn lỏng (§2.3C), và nó cũng không cần — GT911 không nằm trong danh sách chờ.

**Trước khi thăm dò, `bsp_board_init()` gỡ bus** bằng `i2c_master_bus_reset()` của IDF: reset máy
trạng thái I2C rồi phát 9 xung SCL và STOP. Chip I2C không mất điện khi ESP32 reset, nên một chip bị
cắt ngang lúc đang gửi bit 0 cứ giữ SDA thấp chờ xung nhịp kế tiếp; bus khi đó không ai ACK,
`bsp_board_init()` trả lỗi, `ESP_ERROR_CHECK` reset chip, và vòng lặp chỉ dứt khi rút điện — nghi phạm
số một của lần kiosk khởi động lặp 27/09 (E13-T19). Chín xung đủ để chip đẩy xong byte đang dở và thả
SDA ở bit ACK.

Chốt: `bsp_board_init()` thăm dò **PCF8574 `0x20`** tới khi nó ACK, trần **500 ms** (≈100× mốc
5 ms), quá trần thì trả lỗi kèm địa chỉ im. PCF8574 là con duy nhất trên bus mà máy không chạy
được thiếu nó, và là con không phụ thuộc chân của ai. **VL53L1X không nằm trong danh sách chờ**:
XSHUT của nó là một chân của PCF8574, và PCF8574 giữ mức chân qua lần reset của ESP32, nên một
lần reset đúng lúc XSHUT đang thấp để VL53L1X im tới khi `drv_ioexp_init()` trả chân lên — chờ nó
trước bước ấy là máy khởi động lặp mãi (26/09, sau một lượt reset cảm biến đứt giữa chừng).
`drv_tof_init()` tự kéo XSHUT rồi đọc `BootState` tới khi chip lên, và thiếu ToF chỉ làm máy
thành một khung ngắm, không làm máy chết. GT911 cũng không nằm trong danh sách chờ vì địa chỉ
của nó do trình tự reset ở §2.3C quyết định, nên `drv_touch_init()` tự lo con của mình.

#### C. Cảm ứng GT911

| Chân | Nối tới | Ghi chú |
|---|---|---|
| VCC | 3V3 | |
| GND | GND | |
| SDA | GPIO1 | bus chung |
| SCL | GPIO2 | bus chung |
| **INT** | **GPIO14** | GPIO thật (không qua expander) — **ngắt báo có điểm chạm mới** cho `touch_task` (§5.2) **và** dùng để chọn địa chỉ lúc power-up. Sườn ngắt đọc từ thanh ghi cấu hình `0x804D` của chính GT911, không gõ cố định |
| **RST** | **PCF8574 P0** | |

> **Trình tự chọn địa chỉ GT911** (làm trong `drv_touch`): kéo RST = 0 → đặt INT là output, 0 = `0x5D` / 1 = `0x14` → giữ ≥ 10 ms → thả RST = 1 → giữ INT thêm 50 ms → chuyển INT sang input có ngắt.

⚠️ Trình tự này **bắt buộc chạy**, không phải tuỳ chọn. PCF8574 là chân quasi-bidirectional: lúc cấp nguồn mọi chân bật lên HIGH qua nguồn dòng ~100 µA, nên P0 nhả reset GT911 ngay trước khi firmware kịp chạy, và GT911 chốt địa chỉ theo GPIO14 đang thả nổi. Địa chỉ sau power-up là bất định; chỉ lần reset do `drv_touch` chủ động mới quyết định được nó.

**Mốc giữ RST: 10 ms, đã nghiệm thu.** Datasheet GT911 đòi RST giữ thấp ≥ **100 µs**;
`APP_TOUCH_RST_HOLD_MS = 10` là biên gấp 100 lần con số đó. Đo trên board bằng probe chạy
**4 kiểu trình tự × 3 tốc độ bus × 6 mốc chờ**, trong đó có kiểu giữ RST thấp đúng 10 ms:
đọc ra `"911"` **72/72 lần**, kèm thanh ghi cấu hình `version 0x61, x_max 320, y_max 480,
5 điểm`. Cạnh **lên** của RST mới là cạnh chịu ảnh hưởng của nguồn đẩy ~100 µA ở PCF8574,
và mốc giữ INT **sau** khi nhả RST (50 ms) đã phủ nó.

Và **INT phải trả về input sau khi chốt địa chỉ**: nó là ngõ ra *của bộ điều khiển*, giữ nó
ở mức thấp từ phía ESP32 là tranh chấp chân.

⚠️ **Đầu cắm lớp cảm ứng trên module LCD phải vào hẳn.** Cắm lỏng thì bộ điều khiển vẫn ACK
ở `0x5D` và vẫn phục vụ *một* giá trị cho thanh ghi mã sản phẩm — nhưng là giá trị sai, và
**ổn định qua hàng chục lần khởi động**, nên nó trông y như một lỗi logic chứ không như một
lỗi tiếp xúc. Đây là lý do `drv_touch_init()` đòi đúng ba byte `"911"` ở `0x8140` thay vì
tin vào việc con chip có ACK: component GT911 của Espressif in mã sản phẩm ra log mà không
kiểm nó.

#### D. ToF VL53L1X

**Thứ tự chân trên header**, đọc từ module: `VIN · GND · SCL · SDA · GPIO1 · XSHUT`.
Một hàng 6 chân. Bảng dưới nói chân nào đi đâu, không nói thứ tự.

| Chân | Nối tới | Ghi chú |
|---|---|---|
| VIN | **3V3** | Breakout có LDO nên *bản thân nó* chạy được 3,3–5 V, nhưng **đừng nuôi 5 V**: chưa biết trở treo I2C của breakout bám vào `VIN` hay bám vào ngõ ra LDO. Bám `VIN` thì nuôi 5 V là kéo cả bus lên 5 V — đúng cái bẫy §2.3H đã cấm với DS3231. Muốn đổi thì soi mạch breakout trước |
| GND | GND | |
| SDA / SCL | GPIO1 / GPIO2 | bus chung |
| **`GPIO1` của sensor** = ngõ ra ngắt (một số breakout in là `INT`) | **ESP GPIO3** | Không liên quan gì tới `GPIO1` của ESP32 — chân đó là SDA. ESP GPIO3 nằm trong dải RTC GPIO (0–21) → **dùng làm nguồn đánh thức deep-sleep**. ⚠️ Strapping JTAG-source: để hở lúc boot, VL53L1X chỉ kéo xuống sau khi được cấu hình → an toàn |
| **XSHUT** | **PCF8574 P1** | P1 lên HIGH lúc cấp nguồn nên VL53L1X tự chạy ở địa chỉ mặc định `0x29` — đúng thứ ta cần vì chỉ có một con. P1 chỉ dùng để reset lại lúc chạy |

**Cấu hình đo, suy từ dải làm việc đo được.** Recognition chặn dải ở 0,25–0,42 m (§3 lớp
2), nên ToF chỉ cần với tới nửa mét chứ không phải bốn mét:

| Tham số | Giá trị | Vì sao |
|---|---|---|
| Distance mode | **Short** | Với tới 1,3 m, thừa cho 0,42 m, và là chế độ **chống nhiễu sáng môi trường tốt nhất** — kiosk quay ra phòng có đèn và có thể có nắng |
| Timing budget | **33 ms** | Trọn trong chu kỳ 100 ms của `tof_task` (§5.2), còn dư cho jitter |
| Inter-measurement | **100 ms** | Bằng đúng chu kỳ §5.2 đã khai, nên không có phép đo nào bị bỏ |

Ba con này **suy ra từ bảng chế độ của datasheet**, chưa đo trên board — E7-T7 đo lại độ
lệch thật ở 0,25 / 0,35 / 0,42 m rồi chốt.

**Ngưỡng "có người" không nằm ở đây.** Nó là ngưỡng nghiệp vụ, nên theo §4.9 nó ở **NVS
trên kiosk và đổi được bằng `SET_CONFIG`** — khoá `vision.present_mm` của §6.2.1. `drv_tof`
chỉ trả khoảng cách, không tự quyết định có người hay không; việc biến khoảng cách thành
`APP_PRESENCE_ON/OFF` (`app_presence_t`) là của `tof_task`, và §5.3 khai đường truyền của hai event đó.

#### E. Âm thanh MAX98357A (I²S) + loa 4Ω/3W

**Thứ tự chân trên header**, đọc từ module: `LRC · BCLK · DIN · GAIN · SD · GND · Vin` — một hàng
**7 chân**. Ngõ ra loa **không** nằm trên hàng này: module có domino 2 chân riêng ở mép đối diện,
nên **loa đấu thẳng vào module**, board đế không mang đầu nối loa nào.

| Chân | Nối tới | Ghi chú |
|---|---|---|
| VIN | **5V của rail 1** | Không lấy 3V3 vì mất công suất, và **không lấy chân 5V của board**: chân đó đi từ cáp USB, không tải nổi đỉnh 600 mA của amp — đo 10/09: tiếng nhỏ rồi rè, và đường USB của board rớt 3 lần khi phát to |
| GND | GND | |
| **BCLK** | **GPIO45** | GPIO43 đã giao cho `SDO` của LCD (§2.3A). GPIO45 là strapping VDD_SPI nhưng chỉ lấy mẫu **lúc reset**, mà I2S không đẩy chân lúc reset và chân có pull-down nội — đo trên board: kéo lên 20/20 mức cao, kéo xuống 0/20, tức trống thật |
| **LRC / WS** | **GPIO44** | Nguyên là U0RXD, và **có trở kéo lên thụ động sẵn trên board** — đo 10/09: bật trở kéo xuống nội vẫn đọc mức 1, nhưng chip đẩy được cả hai mức nên I2S vẫn đúng. Hệ quả: **rút dây LRC ra thì amp không im mà nhả tiếng rác to**, vì nó vẫn chốt bit từ DIN nhưng lệch hàng khung nên biên độ nhảy gần đỉnh thang. Nghe được tiếng lúc thiếu dây khung không bao giờ là dấu hiệu tốt. 🔬 Thứ kéo lên ấy nhiều khả năng là chân TXD của chip USB-UART CH343 trên devkit (pinout của profharris ghi IO44 = U0RXD nối CH343): nếu đúng thì đừng mở cổng UART của devkit lúc kiosk chạy, vì dữ liệu gửi xuống đè lên WS. Đo mức thấp của WS tại `J7.1` để xác nhận, phải dưới 0,6 V |
| **DIN** | **GPIO46** | Strapping này chỉ chọn mức log ROM, không chặn boot. DIN là input trở kháng cao, pull-down nội của chip đã đủ — không cần hàn điện trở |
| **SD (shutdown/mode)** | **PCF8574 P3** | Kéo LOW khi không phát → hết nhiễu xì. P3 ở mức cao (~3,3 V) chọn kênh trái, đúng khe driver đẩy mẫu mono vào. Chế độ (L+R)/2 cần SD trong khoảng 0,16–0,77 V, tức trở ~1 MΩ lên 5 V đấu với trở kéo xuống ~100 kΩ trong chip; 100 kΩ lên 5 V cho ~2,5 V, vẫn là kênh trái |
| GAIN | để hở | = 9 dB. Nối GND = 12 dB |
| OUT+ / OUT− | Loa | Ngõ ra **cầu (BTL)** — **tuyệt đối không nối OUT− xuống GND** |
| Tụ lọc | 470–1000 µF gần VIN, **chân dài (+) về VIN, chân vạch sọc (−) về GND** | Bắt buộc, nếu không sẽ reset board khi phát to. Cắm ngược cực thì tụ dẫn dòng và kéo sập VIN: amp rè rồi câm hẳn trong khi mọi chân tín hiệu vẫn đúng (đo 10/09). **Tụ đã cắm ngược một lần thì thay tụ mới, không cắm lại**: nội trở tăng vĩnh viễn, và khối ra class-D vẫn băm ~300 kHz kể cả khi đầu vào bằng 0 nên rail thiếu điện tích là rè ngay dù không có tín hiệu. Chân tụ trên breadboard rất dễ lỏng, và **rung của servo che được một chân lỏng** — đo 10/09 mất cả buổi vì chỗ này |

**Ba chân I²S lái ở mức mạnh nhất (`GPIO_DRIVE_CAP_3`), không để mặc định mức 2.** Ở mức 2, tiếng
của kiosk rè ngay khi màn vẽ xem trước, dù dữ liệu tới I²S đủ — `drv_audio` đếm số lần vòng DMA cạn
trong lúc phát và nó bằng 0 — và dù cùng clip ấy qua app `tone` nghe sạch. Đo trên board đế, mỗi lần
đổi đúng một biến, máy tự đọc "Xin cảm ơn" mỗi 8 s:

| Vẽ xem trước | Đọc dòng quét | Lái chân SPI của màn | Lái chân I²S | SD của amp | Tiếng |
|---|---|---|---|---|---|
| không | không | mức 2 | mức 2 | P3 | mượt |
| có | không | mức 2 | mức 2 | P3 | rè |
| có | có | mức 0 | mức 2 | P3 | rè, màn hỏng hình |
| có | có | mức 2 | mức 2 | nối cứng 3,3 V | rè |
| có | có | mức 2 | **mức 3** | P3 | **mượt** |

Tức nhiễu của lượt vẽ màn đẩy lệch sườn xung ngay ở đầu vào amp, và một nguồn lái cứng hơn là đủ giữ
chúng; không phải dữ liệu, không phải chân SD, không phải sườn SPI của màn. Màn ngủ thì không vẽ, nên
nhiễu này chỉ lộ lúc có người đứng trước máy. `drv_audio` đặt mức lái ngay sau khi dựng kênh I²S.

#### F. Chấp hành — servo SG90 + thanh chắn

Board có **một** bộ chấp hành: servo gạt thanh chắn mở cửa mô hình. Không có relay, không có ngõ ra dành sẵn cho khoá điện — lắp khoá sau này là một thay đổi kiến trúc mới, đi qua §1.2 của CLAUDE.md. `svc_door` bọc servo sau `IDoor` (§4.5.5e) để logic chấm công không biết bên dưới là gì và để test trên host cắm được cửa giả vào cùng chỗ.

**Thứ tự chân trên giắc SG90**: `GND (nâu) · VCC (đỏ) · PWM (cam)`. Mass và tín hiệu nằm ở hai
đầu, nên vẽ ngược thứ tự là cắm servo vào thì mass của nó rơi lên chân GPIO38 đang đẩy xung.

| Chân | Nối tới | Ghi chú |
|---|---|---|
| PWM (vàng) | **GPIO38** | Phải là GPIO thật (LEDC hoặc MCPWM, 50 Hz) — **không** qua PCF8574 |
| VCC (đỏ) | **Rail 2 — nguồn 5 V riêng** (§2.5) | SG90 stall ~700 mA và cú sụt áp đó đủ làm ESP32 brownout giữa lúc mở cửa |
| GND (nâu) | GND chung với ESP32 | Bắt buộc chung mass, nếu không xung PWM không có mốc tham chiếu |

Tụ 470 µF sát chân nguồn servo. Xung 50 Hz, độ rộng 500–2400 µs quét hết tầm ~180°. `drv_servo` phát xung từ LEDC timer 1 / kênh 1 (timer 0 / kênh 0 là đèn nền, §2.3A), 14 bit → 1,22 µs mỗi bậc. Lúc khởi động và sau `drv_servo_release()` chân ở mức thấp, không xung: tay servo thả lỏng và motor không ăn dòng. Hai góc cơ khí của thanh chắn khai ở `app_config.h`: **đóng 0°, mở 90°**.

Đo 10/09 bằng cách bật tầng vào của pad và đọc ngược trong lúc LEDC đang lái: 0° / 90° / 180° → **500 / 1450 / 2400 µs**, chu kỳ 20,00 ms, mức nghỉ 0 dù board vốn ghim GPIO38 mức cao (§2.4) — driver ngõ ra của ESP thắng đường kéo đó, nên tín hiệu tới header là thật.

#### G. PCF8574

**Kích thước module: 48 × 16 × 15 mm.** Cao 15 mm nên nó **không lọt xuống dưới tấm màn** (màn
đứng cách board 8,5 mm trên đế cắm), phải đặt ngoài vùng màn.

**Module có hai hàng chân vuông góc nhau, không phải một.** Cạnh dưới (và cạnh trên, nối song song
để nối tiếp nhiều module) là hàng 4 chân `SCL SDA GND VCC`; cạnh phải là hàng 9 chân `P0…P7 INT`.
Board đế vì thế cần **hai đế cắm**, không phải một hàng 16.

`A0/A1/A2` **không phải chân**: chúng là ba bãi hàn chọn địa chỉ trên chính module. Để `0x20` thì
hàn cả ba xuống GND **trên module**, board đế không có đường đồng nào tới đó.

| Chân | Gán cho |
|---|---|
| A0 / A1 / A2 | hàn xuống GND **trên module** → địa chỉ `0x20` |
| SDA / SCL | GPIO1 / GPIO2 |
| INT | không dùng: mọi chân PCF8574 đang dùng đều là ngõ ra, không task nào đọc nó |
| **P0** | GT911_RST |
| **P1** | VL53L1X_XSHUT |
| P2 | dự phòng |
| **P3** | MAX98357_SD |
| P4–P7 | dự phòng |

Trạng thái nhận diện hiện trên LCD nên không có LED rời. Mọi chân P đều lên HIGH lúc cấp nguồn (§2.3.C) — chỉ giao cho P những việc mà mức HIGH lúc khởi động là vô hại: RST và XSHUT thả cao là chip được chạy, SD của amp ở cao là amp thức nhưng chưa có dữ liệu I²S. **Lần ghi đầu tiên của `drv_ioexp_init()` là `APP_IOEXP_BOOT_STATE`**: P0 và P1 cao, P3 thấp. Amp vì thế chỉ thức từ lúc cấp nguồn tới lần ghi ấy (~1,5 s: ROM, bootloader, `drv_lcd_init`); sau một lần reset ESP32 thì P3 còn thấp từ lượt trước và amp ngủ suốt lượt khởi động. Từ đó amp chỉ thức trong lúc `drv_audio` phát một câu. Để P3 cao ở lần ghi đầu thì amp thức thêm ~2,3 s nữa, qua lúc khởi tạo cảm ứng, ToF và camera, với ba chân I²S chưa được cấu hình (đo trên kiosk bench: `drv_ioexp_init` ở 1,5 s, `drv_audio_init` ở ~3,8 s). Cơ cấu mở cửa **không** đi qua PCF8574 vì lý do đó: mức HIGH lúc cấp nguồn trên một chân mở cửa là cửa mở.

#### H. RTC DS3231

**Module không nằm trên board đế.** Nó cắm dựng, thân đứng ra khỏi mặt board, nên board chỉ cần
6 lỗ chứ không phải chừa vùng 19 × 42 mm nào.

**Thứ tự chân**, đọc từ module ZS-042 (42 × 19 mm): hàng 6 chân là
`32K · SQW · SCL · SDA · VCC · GND`; cạnh đối diện có thêm hàng 4 chân `SCL SDA VCC GND`
nối song song để nối tiếp nhiều thiết bị. Board đế dùng hàng 6.

| Chân | Nối tới | Ghi chú |
|---|---|---|
| VCC | **3V3** | **Không nuôi 5 V**: module có trở treo lên chính VCC của nó, nuôi 5 V là kéo SDA/SCL lên 5 V, đúng hai chân của ESP32-S3 và GT911 |
| GND | GND | |
| SDA | GPIO1 | bus chung |
| SCL | GPIO2 | bus chung |
| SQW / 32K | không nối | Đánh thức deep-sleep đã có ngắt VL53L1X ở GPIO3 (§2.3D) |

Không tốn thêm chân GPIO nào, chỉ thêm một địa chỉ trên bus I2C đang có, nên `m_i2c` (§5.3)
đã đếm sẵn nó là thiết bị thứ tư. Module bán kèm một EEPROM AT24C32 ở `0x57`: **không dùng**,
vì chỉ `sys_storage` được giữ dữ liệu bền và trong kế hoạch không có EEPROM ngoài.

⚠️ **Pin trên module.** Loại ZS-042 phổ biến có mạch sạc cho pin LIR2032. Cắm pin CR2032
không sạc lại vào đó thì phải bỏ điện trở sạc trước, không thì pin phồng. Soi bằng mắt khi
hàng về, trước khi cấp nguồn lần đầu.

#### I. Hàn hàng chân cho module cắm xuống board đế

Luật chung cho cả năm module, vì sai một lần là hỏng một module:

**Mọi hàng chân của một module phải chĩa cùng một phía, và phía đó là xuống board đế.** Module
nằm ngửa, mặt linh kiện hướng lên, đọc được chữ sau khi lắp, và thứ tự chân khớp đúng silkscreen.
Hàn ngược lên mặt linh kiện thì phải lật úp module mới cắm được, và khi đó **thứ tự chân soi
gương** — VCC vào chỗ SCL. Lỗ khoan đối xứng nên nhìn board không bao giờ thấy sai, chỉ lộ lúc
cắm module vào, mà lúc ấy board đã in xong.

**Cắm hàng chân xuống đế trên board trước, rồi mới úp module lên hàn.** PCF8574 có hai hàng vuông
góc cách nhau 48 mm; hàn rời từng hàng thì lệch một hai độ là hai hàng không còn khớp hai đế.
Để đế trên board làm khuôn thì nó tự thẳng.

**Ngoại lệ duy nhất: PCF8574.** Hai hàng chân của nó chĩa hai phía ngược nhau, nên chỉ một hàng
cắm xuống được. **Hàng 4 chân nguồn hàn chĩa xuống, cắm vào đế `J5`.** Hàng P giữ nguyên chĩa
lên: dây cắm vào chân P ở đầu này, đầu kia tuốt trần **hàn xuống hàng lỗ `J13`** đặt cạnh module.

`J13` có đủ **9 lỗ** dù chỉ ba sợi được hàn (`P0 P1 P3`) — sáu lỗ còn lại để sau này thêm tín
hiệu mà không phải cắt board.

Hàng chân nào không dùng thì **để trống, đừng hàn** — hàng 4 chân I2C thứ hai của PCF8574 chỉ
để nối tiếp thiết bị khác, mà board đế đã có đế riêng cho từng thiết bị rồi.

**Tên chân in lụa phải nằm ngoài thân module, không nằm dưới nó.** Chỗ duy nhất cần đọc tên
chân là lúc cắm module vào và lúc dò lỗi — mà đó đúng là lúc thân module đậy lên vùng của nó.
Chữ in trong vùng ấy đọc được cho tới đúng giây phút nó trở nên cần thiết, rồi biến mất.

Luật khi vẽ: chữ chạy **vuông góc với hàng chân**, và mọc ra **phía mép gần nhất của khung
module**, không phải theo một hướng cố định. Hệ quả là mỗi con một hướng — `J5` hất lên vì thân
PCF8574 dài 48 mm đổ xuống dưới nó, `J3` hất xuống vì tấm màn cao 107 mm đổ lên trên, `J7` hất
sang trái. Chiều cao board (121 mm) và khe giữa tấm màn với khung con amp đều là hệ quả của luật
này chứ không phải chọn trước. `tools/check_pcb.py` bắt lại: chữ nào rơi vào khung module thì fail.

**Chữ in lụa: cao 0,8 mm, nét 0,15 mm, nên đặt in ở JLCPCB phải chọn chữ high-precision.** Hãng
cam kết hai mức: chữ thường từ cao 1,0 mm, nét 0,15 mm; chữ high-precision, chọn lúc đặt hàng, từ
cao 0,8 mm, nét 0,10 mm (Character Design Specifications, tra 02/11/2026). Dưới mức cam kết thì
hãng được quyền in mờ hoặc bỏ hẳn mà không báo, mà cả bộ in lụa này tồn tại để cắm module khỏi
phải tra bảng: mất chữ là mất hết công. Nét 0,15 đậm hơn tỉ lệ 1:6 của cỡ chữ 0,8 (0,12) một chút,
cho chữ dễ đọc hơn. Đường bao thân linh kiện vẫn giữ **0,12** của thư viện
KiCad: đó là nét thẳng dài, in bao giờ cũng ra, mà sửa nó thì dấu chân lệch khỏi thư viện và DRC
dựng lại cả loạt cảnh báo `lib_footprint_mismatch`.

**Ba khe quanh tấm màn để bằng nhau: 7,3 mm.** Tấm màn cách devkit, cách khung PCF8574 và cách
khung MAX98357A đúng một khoảng. Con số 7,3 không chọn cho đẹp mà do **thân tụ `C4` chặn**: nó
6,3 mm và nằm trong khe bên trái, nên khe không hẹp hơn được. Cân bằng bằng cách đẩy tấm màn
sang trái 1,46 mm và cả cụm bên phải sang phải 1,85 mm — chia đôi đơn thuần thì ra 6,38 mm và
con tụ chỉ còn hở 0,04 mm mỗi bên.

**Board đế có lỗ bắt của riêng nó — `H5`…`H8`, bốn lỗ M3.** Bốn lỗ `H1`…`H4` giữ *tấm màn vào
board*, không giữ *board vào cái gì*. Thiếu chúng thì cả cụm màn cộng board treo lơ lửng trong
vỏ, mà hai con domino lại là chỗ người ta vặn vít siết dây vào — lực đó phải có chỗ truyền xuống.

Bốn lỗ **đúng bốn góc**, cách mép board 5 mm. Hai góc vốn bị chiếm — góc trên trái có thân con
ToF, góc dưới phải có hai con domino — nên **con ToF dịch phải 2 mm và hai domino dịch lên 2 mm**
để nhường chỗ. Dịch linh kiện rẻ hơn là bỏ góc: lỗ bắt nằm giữa mép thì board vẫn vênh được ở
góc, mà góc lại đúng chỗ vỏ máy đỡ.

Cùng cỡ **M3 Ø3,2** với lỗ bắt màn, nên cả board chỉ dùng một cỡ vít.

**Khung thân của mọi module ở hàng trên bắt đầu cùng một đường: mép trên tấm màn, y = 7.** Trước
đó VLX cao hơn 2 mm và PCF8574 cao hơn 1 mm — không phải quyết định nào cả, chỉ là số gõ vào lúc
xếp thô. Ba khung lệch nhau vài milimét thì nhìn ra ngay là board chưa được căn, và cái nhìn đó
đúng: chưa ai căn thật. Devkit tụt xuống theo VLX để cột trái giữ nguyên khoảng cách.

**Đế cắm phải nằm chính giữa khung của module nó đỡ.** Lệch thì module ngồi hẫng một bên, và
trên board đế nó hiện ra thành cái khung nét đứt không cân với hàng lỗ bên trong. Căn theo
**trục mà hàng chân chạy** — hàng ngang căn theo chiều ngang khung, hàng dọc căn theo chiều dọc.
`tools/check_pcb.py` bắt lệch quá 0,3 mm.

Luật đó áp cho **cả tên linh kiện** (`J3`, `J5`, …), không riêng tên chân — chữ `J5` nằm dưới
thân con PCF8574 thì cũng vô dụng y như chữ `SCL` nằm đó. Tên linh kiện đặt ở **đầu hàng chân**,
lùi ra cùng phía với tên chân. Riêng bốn lỗ vít màn thì **ẩn hẳn chữ `H1`…`H4`**: một lỗ khoan
Ø3,2 tự nó đã nói nó là lỗ vít, còn chỗ in thì nằm gọn dưới tấm màn.

### 2.4 Chân trống sau khi lắp hết

| GPIO | Trạng thái |
|---|---|
| GPIO45 | **đã giao cho `BCLK` của loa** (§2.3E) — chân GPIO thường cuối cùng của board |
| GPIO48 | LED RGB WS2812 onboard — dùng làm đèn báo trạng thái hệ thống |
| GPIO0 | nút BOOT onboard — dùng làm nút "factory reset" (giữ 5 s) |

**Hết chân GPIO thường.** Cần thêm đường điều khiển chậm thì lấy ở PCF8574 — còn P2 và P4–P7.
Board đế **không mang đầu nối nào cho mấy chân đó**: hàng P trên module vẫn hở, nên sợi dây mới
hàn thẳng từ module tới nơi cần, không đi vòng qua board.

**Ba chân sau không dùng được làm ngõ vào trên board này**, đo bằng cách bật điện trở kéo
lên rồi kéo xuống với **không cắm gì cả** và xem chân có đi theo không:

| Chân | Kéo lên | Kéo xuống | Kết luận |
|---|---|---|---|
| GPIO38 | 20/20 cao | **20/20 cao** | board ghim mức cao — vẫn làm ngõ ra được: LEDC kéo pad về 0 (§2.3F) |
| GPIO48 | **0/20 cao** | 0/20 | board ghim mức thấp |
| GPIO0 | 20/20 cao | 20/20 cao | điện trở kéo lên của nút BOOT ghim cao |

Nên câu "cần đường nhanh thì lấy GPIO48" **chỉ đúng cho ngõ ra**. Muốn thêm một ngõ vào thì
phải lấy lại từ một chân đang dùng, và **phải đo mức nền của chân đó trước khi cắm gì vào** —
chân bị ghim mức cho ra số liệu rất ổn định mà không chứa thông tin nào về thiết bị bên kia.

### 2.5 Ngân sách nguồn

Hai rail, chung mass. Board đế nhận điện qua đúng hai domino vít: `J10` cho rail 1, `J11` cho rail 2.

**Rail 1 — 5 V / 2 A, logic và ngoại vi**

| Tải | Dòng điển hình | Dòng đỉnh |
|---|---|---|
| ESP32-S3 (Wi-Fi TX) | 100 mA | **350 mA** |
| OV5640 (đang stream) | 120 mA | 200 mA |
| LCD ST7796 + backlight | 100 mA | 150 mA |
| MAX98357A + loa 3W | 30 mA | **600 mA** |
| VL53L1X | 20 mA | 40 mA |
| GT911 | 5 mA | |
| **Tổng** | ~375 mA | **~1.34 A** |

Đỉnh 600 mA của amp ứng với tín hiệu tới loa có đỉnh khoảng 63 % thang, còn trong mức ra sạch của
amp (~4,5 V đỉnh ở 1 % THD trên loa 4 Ω); dòng amp đi theo bình phương biên độ. Mọi clip trong `assets`
có đỉnh nửa thang (§6.2.8), nên ở 100 % âm lượng amp cần khoảng 380 mA, ở mức gieo 70 % khoảng 185 mA 🔬.

**Rail 2 — 5 V / ≥ 1 A, cơ cấu chấp hành**

| Tải | Dòng điển hình | Dòng đỉnh |
|---|---|---|
| SG90 | 150 mA | **700 mA** (kẹt) |

Tách rail 1 khỏi rail 2 vì hai đỉnh trùng nhau: kiosk phát tiếng báo đúng lúc mở cửa. Chung một rail thì 1,34 A của đỉnh amp cộng 0,7 A của servo đủ kéo sụt áp và reset ESP32.

**Rail 2 không được là sạc dự phòng.** Sạc dự phòng tự ngắt ngõ ra khi tải dưới ngưỡng vài chục mA, mà servo đứng yên gần như không ăn dòng — đo 10/09 trên bàn: servo "chết" dù xung ở GPIO38 đúng từng micro giây, chỉ vì sạc đã tắt từ lúc nào. Kiosk thật dùng adapter 5 V thường; trên bàn thử thì phải giữ tải liên tục (servo quét, hoặc tải giả) cho sạc không ngủ.

Tụ: 1000 µF gần jack 5 V, 470 µF gần MAX98357A, 470 µF gần chân nguồn servo, 470 µF ở đầu vào
`U2`, 100 µF ở đầu ra `U2` ngay sát tấm màn. Tụ trên rail 5 V chịu từ **10 V** trở lên, con 100 µF
trên `+3V3_LCD` từ **6,3 V**. Thân phải đúng cỡ footprint: Ø10 bước 5,0 cho 1000 µF, Ø8 bước 3,5
cho ba con 470 µF, Ø5 bước 2,0 cho 100 µF. Loại áp cao hơn cùng dung lượng thường to hơn một cỡ,
nên đừng mua dư áp quá xa mức trên.

**Tấm màn không ăn thẳng `+3V3` của devkit nữa.** Rail riêng `+3V3_LCD` do `U2` — một module ổn
áp 3,3 V ba chân cắm đế — lấy từ `+5V_R1` mà ra, và chỉ nuôi đúng `J3.1`. Ba cảm biến I2C với
trở treo `R1` vẫn ở `+3V3` của devkit. `U2` tiêu tán `(5 − 3,3) × 0,1 A ≈ 0,17 W`, không cần tản.

Con 100 µF của màn phải là loại **thân Ø5 mm**, không phải Ø6,3. Khe nó nằm rộng 7,30 mm (§2.3A) nên thân 6,3 chỉ hở 0,25 mm mỗi bên, còn 5 mm hở 0,90. Tụ Ø5 có bước chân **2,0 mm**, nên `C4` dùng footprint bước 2,0; con Ø6,3 bước 2,5 thì phải bóp chân mới cắm được.

#### Đường mass — quyết định lúc đi dây, không phải lúc vẽ sơ đồ

Sơ đồ nguyên lý chỉ khai được rằng mọi chân GND **cùng một nút**. Đồng thì có điện trở, nên
700 mA của servo chạy qua một đoạn đồng sẽ tạo ra một hiệu điện thế trên chính đoạn đó; thiết
bị nào lấy mass qua đoạn ấy sẽ thấy mass của mình nhấp nhô theo servo. Với MAX98357A thì cái
nhấp nhô đó được khuếch đại ra loa. Năm luật dưới đây có hiệu lực ở bước đi dây PCB.

| # | Luật | Hỏng thế nào nếu bỏ |
|---|---|---|
| 1 | Hai mass gặp nhau tại **đúng một điểm**, giữa `J10.GND` và `J11.GND`, sát hai domino | Gặp hai chỗ là thành vòng; dòng servo chia một phần chạy qua đồng của rail 1 |
| 2 | Mỗi tải nặng về **thẳng** domino của nó: servo → `J11.GND`, amp → `J10.GND` | Đi vòng qua nhau là dùng chung đoạn đồng, tức dùng chung cả nhiễu |
| 3 | Tụ 470 µF đặt **sát chân** amp và sát chân servo, không sát domino | Cú 600 mA của amp phải chạy dọc dây về nguồn thay vì lấy ngay tại chỗ (§2.3E) |
| 4 | Vòng nguồn–mass của amp phải **ngắn và khép kín**, tránh xa bus I2C | Khối ra class-D băm ~300 kHz **kể cả khi đầu vào bằng 0** (§2.3E), đủ để vào SDA/SCL |
| 5 | Hai dây loa đi thành **một cặp**, xoắn vào nhau, tránh bus I2C | Ngõ ra là cầu: cả hai dây đều dao động, không dây nào là mass (§2.3E) |

#### Đường dương — cùng một vấn đề, và năm luật trên không phủ

Năm luật trên đều nói về mass. Nhưng đồng có điện trở ở **cả hai chiều**: nếu 600 mA của amp
chạy qua đoạn đồng mà devkit đang lấy điện, nó kéo sụt đúng chỗ ESP32 ăn. Về sơ đồ thì `J10`,
`U1.5V` và `J7.VIN` cùng một net nên nối kiểu gì cũng "đúng"; về vật lý thì không.

| # | Luật | Hỏng thế nào nếu bỏ |
|---|---|---|
| 6 | Mỗi tải nặng đi **thẳng** từ domino của nó, không mượn nhánh của tải khác. `J10 → U1` và `J10 → J7` là **hai nhánh song song**, không bao giờ là `J10 → U1 → J7` | Nối chuỗi là dòng đỉnh của amp chạy qua đoạn đồng của devkit — tái hiện đúng cú brownout đã đo ở §2.3E, lần này trên board in |
| 7 | Tụ trữ bám vào **chân tải**, không bám vào domino: `C2` treo trên `J7.VIN`, `C3` trên `J9.VCC` | Bám domino là tụ nạp cho cả rail thay vì cho riêng tải, mất tác dụng của luật 3 |

#### Tải nhìn thấy được — hai luật rút ra từ vụ nhấp nháy 19/09

Bảy luật trên bảo vệ thứ **nghe được** (amp) và thứ **đo được** (sụt áp devkit). Dãy LED đèn nền
là loại thứ ba: nó **nhìn thấy được**, và nó không có gì ổn áp — độ sáng bám thẳng theo hiệu điện
thế đặt lên nó. Một gợn 1 % trên rail là 1 % độ sáng, mà mắt người thấy được mức đó.

| # | Luật | Hỏng thế nào nếu bỏ |
|---|---|---|
| 8 | Tải **không tự ổn áp mà mắt nhìn thấy được** phải có **ổn áp riêng**, và chân đất của ổn áp phải là **cùng một nút cục bộ** với chân đất của tải. Không phải chỉ một nhánh đồng riêng | `LCD` ăn chung ngõ ra LDO của devkit với lõi 240 MHz và PSRAM 80 MHz: **đo 19/09, nhấp nháy thấy rõ trên nền trắng**, không thanh ghi nào của ST7796S chữa được vì lỗi không nằm ở tấm kính |
| 9 | Rail nuôi một module **dùng chung bus với ESP** phải là **3,3 V**. Trở treo của module lấy điện từ rail của chính nó | Cấp 5 V cho module màn thì trở treo `SCL` của nó kéo đường I2C vượt mức chân ESP chịu được: **đo 19/09, trượt SCL 0,76 % so với 0,10 %, p = 0,00001** |

Luật 8 giải thích luôn vì sao chỉ tách đường **dương** là không đủ: mốc đất của tải cũng lắc theo
dòng của tải khác, mà LDO giữ ngõ ra so với **chân đất của chính nó**, nên hễ đất của tải và đất
của ổn áp là một nút thì mọi dao động chung đẩy cả hai đầu đi cùng nhau và tải không thấy gì.
Trên board đế điều đó thành chuỗi `U1.40 → C5.2 → U2.2 → C4.2 → J3.2`: đất tấm màn đóng lại ở
chân đất `U2` chứ không đi tiếp.

**Luật 9 loại thẳng phương án nối `J3.1` vào `+5V_R1`**, dù module có khai là ăn được 5 V.

`U2` là tải **duy nhất** được phép mượn nhánh của tải khác (`U1.20 → U2.1`, tức luật 6 không áp).
Lý do là cơ chế của luật 6 không còn: nó ăn **100 mA đều đặn**, không có đỉnh để đẩy sang ai, còn
đỉnh 350 mA của devkit tới đầu vào `U2` thì rơi trên ~110 mm đồng 1,0 mm thành **18 mV**, và LDO
với biên dropout 1,7 V nuốt gọn. Đổi lại được đoạn 5 V ngắn thay vì kéo 115 mm cắt ngang board.

Hai luật này khai thẳng trong `hardware/gen/gen_pcb.py` ở `RAIL_TREE` — từng đoạn dây một, chứ
không để thuật toán tự tìm cây ngắn nhất. Cây ngắn nhất sẽ nối chuỗi, vì nối chuỗi thì ngắn hơn.

**Chân giữa của một hàng ba chỉ có hai lối ra.** `U2.2` bị `U2.1` và `U2.3` kẹp hai bên nên chỉ
đi lên hoặc đi xuống được; khai cho nó ba mối là router quay 8 lượt rip-up rồi bỏ cuộc. Chuỗi
đúng cho nó đúng một mối vào từ trên và một mối ra dưới. Cùng lý do, `C5` phải đặt **đứng** để
chân dương ra ngang còn chân âm ra dọc, chứ nằm ngang thì hai chân cùng một hướng và chân này
chắn chân kia.

⚠️ **Chân `5V` của devkit nối với VBUS của USB.** Chính phép đo ở §2.3E chứng minh: lúc lấy điện
cho amp từ chân đó thì đường USB của board rớt. Nghĩa là khi vừa cắm USB vừa vặn dây vào `J10`,
nguồn ngoài và cổng USB của máy tính **đấu song song**. Trên bàn thường không sao, nhưng nguồn
ngoài cao hơn 5 V rõ rệt thì nó đẩy ngược vào cổng USB. Ngoài thực địa không có USB nên không
gặp; chỉ là chuyện của bàn thử.

#### Đi dây — cái máy tìm đường, luật thì người khai

Board **2 lớp**. Đường nguồn **1,0 mm đi mặt sau**, tín hiệu **0,25 mm đi mặt trước**; đường nào bí
thì lật sang mặt kia, và chỗ lật là một **via**. Mọi chân đều xuyên lỗ nên một đường đi trọn vẹn ở
mặt sau vẫn tới được chân mà không tốn via nào.

**Via nguồn khoan to hơn via tín hiệu** — Ø0,6 so với Ø0,4. Theo IPC-2221 (1 oz, 10 °C) với thành
mạ **18 µm**, mức trung bình JLCPCB công bố, lỗ Ø0,4 chỉ chịu **0,87 A**, dưới 0,91 A mà via mass
nặng nhất trên board gánh (đường về của devkit + màn + ba con I2C). Ø0,6 đưa lên **1,17 A**, dư 29%.
Dây 1,0 mm thì chịu **2,39 A** so với đỉnh 1,34 A của rail 1, không phải lo.

**Router giữ khe rộng hơn mức netclass đòi.** Netclass vẫn là 0,2 mm cho tín hiệu và 0,3 mm cho
nguồn — DRC chấm theo đúng đó — nhưng router đi với 0,25 và 0,35, nên nó tự tránh những lối chỉ
vừa khít. Kết quả: khe đồng hẹp nhất toàn board **0,255 mm** thay vì 0,215, không còn cặp nào dưới
0,25 mm, và đường đi đơn giản hơn nên cũng ít via hơn; bản hiện tại có 46 via (§2.5). Đi sát đúng mức tối
thiểu thì DRC vẫn qua, nhưng không còn chỗ nào cho sai số ăn mòn của xưởng.

**Ba dây I²S giữ xa nhau và giữ xa I²C, vì board không có mặt đất.** Đồng mặt sau là những nhánh
nguồn rời, không phải một mặt phẳng, nên dòng về của một dây tín hiệu chạy rất xa nó và mỗi cạnh
xung in sang dây nằm cạnh. Cặp nguy nhất là `AUDIO_BCLK` cạnh `AUDIO_DIN`: hai dây cùng đi từ devkit
tới `J7`, nên xung in sang DIN tới amp đúng lúc cạnh BCLK lấy mẫu nó. Đổ đồng làm mặt đất không
phải lối ra: một mặt `GND` liền nối hai đất ở mọi chỗ, phá thẳng luật 1 và 2. Router vì thế giữ
thêm khoảng hở dọc đường chạy: **2,0 mm** giữa hai dây I²S bất kỳ; **3,0 mm** giữa dây I²S và
`I2C_SDA`/`I2C_SCL`, vì WS lật 32.000 lần mỗi giây không ngừng mà master I²C chỉ lọc xung ngắn hơn
7 chu kỳ; **1,0 mm** giữa `AMP_SD` và cặp I²C, vì SD ở mức cao chỉ là nguồn ~100 µA của PCF8574. Luật
bỏ qua trong bán kính 4 mm quanh hai chân một đoạn dây nối, vì chân header cách nhau 2,54 mm. Đo
trên đồng đã đi: BCLK và DIN chạy trong 2 mm của nhau **4,2 mm** thay vì 85,5 mm, chỉ còn ở chỗ vào
chân `J7`; SD cách SDA hẹp nhất **1,17 mm** thay vì 0,37 mm.

**Không đồng nào trong bán kính 3,5 mm quanh tám lỗ vít.** Luật này không phải luật điện, nên DRC
không bao giờ bắt: khoảng cách đồng tới **mép lỗ** thì DRC chấm, còn thứ đè lên mặt board là **đầu
vít và trụ đồng**, rộng hơn lỗ nhiều. Vít M3 pan head Ø5,6; trụ lục giác M3 Ø5,2–5,8; long đen M3
Ø7,0 — lấy cái to nhất, vùng cấm là **Ø7,0, tức bán kính 3,5 mm, cả hai mặt**, chặn cả dây lẫn via.

Trước khi có luật này router chỉ tránh lỗ đúng bằng khoảng cách netclass — 1,97 mm tính từ tâm — nên
đồng chui vào đúng chỗ kim loại sẽ đè, chỉ còn lớp sơn phủ ~20 µm ngăn. Ba chỗ đã thành bẫy thật:
`H1` và `H2` có `I2C_SCL` mặt trước với `GND` mặt sau dưới **cùng một con vít** (nứt sơn là chết cả
bus I2C), `H4` có `+3V3` **và** `GND` cùng nằm mặt sau dưới một đầu vít — chập thẳng nguồn. Giá của
vùng cấm: **5 đoạn dây**, 0 via, khe đồng hẹp nhất không đổi.

**Mọi via đều bịt mask cả hai mặt.** Sơn phủ kín vành đồng quanh via — lỗ vẫn khoan, thành vẫn mạ,
vẫn dẫn giữa hai mặt, chỉ là không còn đồng trần. Được ba thứ: module đứng bên trên không thể chạm
vào via nằm dưới nó, in lụa in đè lên được (xưởng gọt in lụa khỏi chỗ đồng trần, nên tên chân in
qua via là mất chữ), và không có đồng trần nào để oxy hoá. Mất một thứ: không chọc que đồng hồ vào
via đo được nữa — board này via không phải điểm đo nên không mất gì. Ngoài ra router vẫn chặn sẵn
không đặt via dưới chữ, và `check_pcb` kiểm lại.

JLCPCB chỉ bảo đảm bịt kín lỗ tới **Ø0,5** (khuyên ≤ 0,4), và không nhận khiếu nại với lỗ to hơn
(Five Via Finishes, tra 02/11/2026). 31 via tín hiệu Ø0,4 nằm trong mức đó; 15 via nguồn Ø0,6 thì
miệng lỗ có thể hở đồng. Vẫn giữ Ø0,6 vì dòng ở đoạn trên: via Ø0,5 chỉ còn khoảng 1,02 A, dư 12%.
Lỗ hở chỉ lộ đồng của chính net ấy, và không via nào nằm trong vùng cấm quanh lỗ vít.

**Bảy luật trên không phải là thứ máy tự tìm ra được.** Router đi theo cây khai sẵn trong
`RAIL_TREE` của `hardware/gen/gen_pcb.py` — từng nhánh một — và **các nhánh của cùng một cây chặn
lẫn nhau** lúc tìm đường, nên hai tải không bao giờ dùng chung đoạn đồng mà luật 6 cấm. Mass tách
làm hai net rời (`GND@1`, `GND@2`) chặn nhau y hệt, rồi nối lại bằng đúng một đoạn `GND@tie` giữa
hai domino — đó là luật 1, thành ra đúng nghĩa đen chứ không còn là lời dặn.

Một chân bị hai chân khác kẹp trong hàng thì **chỉ còn hai lối ra**, nên không chân nào ở chỗ chật
được phép đẻ quá hai nhánh. Cây mass xếp lại theo đúng ràng buộc đó: ba nhánh rời `J10.2` (chỗ
rộng), còn các chân trong hàng thì nối chuỗi hai một.

**Điểm sao của rail 1 là chân domino cộng chân tụ `C1`**, không phải riêng chân domino. `C1` cố ý
nằm chồng lên hai chân của `J10` (đoạn trên), nên tải rẽ nhánh ngay tại chân tụ — đoạn đồng dùng
chung chỉ còn 5 mm giữa domino và tụ, mà rẽ ngay tại tụ trữ mới đúng là chỗ nên rẽ.

`tools/check_pcb.py` đọc lớp đồng đã vẽ rồi kiểm lại luật 1, 2, 6, 7 bằng cách **cắt chân ra khỏi
đồng và xem cái gì còn dính nhau**. Cần thiết vì **DRC của KiCad không thấy được mấy luật này**:
board nối chuỗi `J10 → U1 → J7` vẫn cho DRC 0 vi phạm, chỉ `check_pcb` bắt.

Luật 5 là luật **đi dây trong vỏ máy**, không phải luật PCB: loa đấu thẳng vào domino của
chính module MAX98357A, nên `OUT+` và `OUT−` không có net nào trên board đế và board đế
không mang đầu nối loa (§2.3E). `OUT−` **không bao giờ** nối xuống GND — kể cả khi bắt vít
loa vào khung máy.

**Hai domino đặt sát nhau hết mức đường bao cho phép**, nên luật 1 gần đúng nghĩa đen: `J10.GND` và `J11.GND` cách nhau **11,5 mm**. Bước bốn con ốc ra **5 / 6,5 / 5 mm** — không đều được vì đường bao hai domino chạm nhau ở 6,5, ép sát hơn là hai khung chồng lên nhau. Tụ `C1` đặt **lệch hẳn về `J10`**, hai chân nằm đúng trên hai chân của nó. Nó mang net `+5V_R1`, không dính gì tới `+5V_R2` của `J11` — kê nó cân giữa hai domino là vẽ ra một quan hệ điện không có thật, và kéo dài đoạn đồng tới đúng cái domino cần nó. Rail 2 không có tụ trữ ở domino: 470 µF của nó nằm sát chân servo theo luật 3.

### 2.6 Datasheet

Bảng này là **nguồn** của danh sách; bản PDF tải về nằm ở `hardware/datasheets/` và không vào git
(§4.1). `hardware/datasheets/INDEX.md` nối tên file với đúng dòng dưới đây kèm sha256, để tải lại
được đúng bản đã dùng — hãng có sửa datasheet mà không đổi URL.

| Linh kiện | Datasheet |
|---|---|
| **Board ESP32-S3-CAM (GOOUUU) — thứ tự chân hai hàng** | https://github.com/profharris/GOOUUU_ESP32-S3-CAM |
| ESP32-S3 (SoC) | https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf |
| ESP32-S3-WROOM-1 (module N16R8) | https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf |
| ESP32-S3 Technical Reference Manual | https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf |
| OV5640 (camera) | https://cdn.sparkfun.com/datasheets/Sensors/LightImaging/OV5640_datasheet.pdf |
| VL53L1X (ToF) | https://www.st.com/resource/en/datasheet/vl53l1x.pdf |
| VL53L1X ULD API (driver C) | https://www.st.com/en/embedded-software/stsw-img009.html |
| ST7796S (LCD controller) | https://www.buydisplay.com/download/ic/ST7796S.pdf |
| GT911 (touch) | https://www.crystalfontz.com/controllers/GOODIX/GT911/458/ |
| MAX98357A (I²S DAC/amp) | https://www.analog.com/media/en/technical-documentation/data-sheets/MAX98357A-MAX98357B.pdf |
| PCF8574 (I/O expander) | https://www.ti.com/lit/ds/symlink/pcf8574.pdf |
| DS3231 (RTC) | https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231.pdf |
| SG90 (servo) | http://www.ee.ic.ac.uk/pcheung/teaching/DE1_EE/stores/sg90_datasheet.pdf |

---

## 3. Kỹ thuật tối ưu model — 6 lớp

Xếp theo đúng thứ tự thực hiện.

### Lớp 1 — Kiến trúc (làm TRƯỚC khi train)

| Kỹ thuật | Nội dung | Áp cho |
|---|---|---|
| Chọn op thân thiện INT8 | **TFLM:** thay SiLU/HardSwish/GELU/**PReLU** → **ReLU6** hoặc **ReLU**. Sigmoid trong khối SE → **HardSigmoid dạng ReLU6(x+3)/6** khi tự train. **Trọng số nhập có SE** thì giữ Sigmoid gốc: `LOGISTIC` và `MEAN` chạy kernel tham chiếu trên vector đã gộp về 1×1, ba khối tốn **46 ms** đo trên board (`latency.md` §11), đổi HardSigmoid là đổi hàm đã học. **ESP-DL:** `PRelu` và `Sigmoid` đều có kernel, nên trọng số nhập giữ nguyên hàm kích hoạt gốc | cả 3 |
| Kiểm tra op của runtime **trước khi train** | **TFLM:** ESP-NN chỉ tăng tốc `CONV_2D`, `DEPTHWISE_CONV_2D`, `FULLY_CONNECTED`, `ADD`, `MUL`, `AVG/MAX_POOL`, `SOFTMAX`. Op ngoài danh sách → rơi về kernel C tham chiếu, chậm 10–40×. **ESP-DL:** không có kernel tham chiếu để rơi về — op nào không đăng ký trong `dl_module_creator.hpp` thì `dl::Model` **bỏ dở lúc nạp** và model không có tensor ra. `Expand` là một op như vậy (§3 lớp 2, recog). `export/espdl_op_check.py` đối chiếu từng file `.espdl` với danh sách đó | cả 3 |
| Tránh op không có kernel | `RESIZE_BILINEAR` động, `TRANSPOSE_CONV`, `GATHER`, `ARGMAX` → chuyển ra hậu xử lý viết tay bằng C | detect (NMS, decode anchor) |
| Số kênh về bội số 8/16 | ESP-NN SIMD nạp 16 byte/lần; kênh lẻ = padding phí | cả 3 |
| Giảm độ phân giải đầu vào | detect **160×120** · anti-spoof **80×80** (V1SE nhập) · recog **112×112** ở cả hai runtime (w32 tự train `1750` đọc 113×113) | cả 3 |
| Cho feature map lẻ ở mỗi lần stride-2 | Hết `PAD` — xem dưới | cả 3 |
| Gộp kênh bằng `AvgPool2d` cỡ cố định | `AdaptiveAvgPool2d(1)` xuất ra `MEAN`, **không có kernel esp-nn**; cỡ cố định ra `AVERAGE_POOL_2D`, có | khối SE |
| Width multiplier thay vì pruning | Scale kênh 0.75× / 0.5× rồi train lại từ đầu — ổn định hơn prune sau | cả 3 |

**Feature map lẻ ở conv stride-2 thì không sinh `PAD`.** TFLite `CONV_2D` chỉ diễn đạt được `SAME` và `VALID`; pad nào không trùng `SAME` phải thành op riêng, mà `PAD` không có kernel esp-nn. Với `k=3, s=2`:

| Đầu vào của conv | `SAME` cần | PyTorch `padding=1` cho | Gộp được? |
|---|---|---|---|
| chẵn N | 1 ô, đặt lệch (0,1) | 2 ô, đối xứng (1,1) | ❌ sinh `PAD` |
| **lẻ N** | 2 ô, đối xứng (1,1) | 2 ô, đối xứng (1,1) | ✅ |

Nên **recognition đổi đầu vào 112 → 113**: chuỗi hạ mẫu thành 57 → 29 → 15 → 8, lẻ ở mọi bước, và cả bốn `PAD` biến mất mà **không đụng tới một conv nào** — kernel giữ nguyên 3×3, trường tiếp nhận giữ nguyên. Giá phải trả: kernel global khép sổ 7×7 → 8×8 (+7.680 tham số) và activation to hơn 1,8%. Đo được 82 ms, xem `docs/measurements/latency.md`.

Hệ quả: `align.cpp` warp ra **113×113**, và `decode` của loader cũng đưa ảnh MS1MV3 về 113 — cả hai đều là "khuôn mặt đã căn, dựng lại ở 113×113", nên train và thiết bị nhìn thấy cùng một thứ.

**Luật lẻ này là luật của TFLite, không phải của ESP-DL.** `Conv` của ESP-DL mang thẳng bốn số
pad của ONNX, nên pad đối xứng trên map chẵn không sinh op riêng nào. Recog chạy trên ESP-DL vì
thế giữ đúng **112×112** của trọng số gốc: đổi sang 113 là đổi hình dạng kernel khép sổ 7×7, tức
đổi trọng số đã học. `align.cpp` và `align.py` đều lấy cạnh ảnh từ chính model — từ graph ở
firmware, từ `model.input_hw` ở Python — nên cùng một code dựng được cả 112 lẫn 113.

Anti-spoof theo cùng quy tắc: **80 → 81**, chuỗi thành 41 → 21 → 11 → 6, và 8 `PAD` (4 mỗi backbone) biến mất. Kernel khép sổ 5×5 → 6×6. `preproc.cpp` cắt theo cạnh đầu vào của graph: 81×81 với student, 80×80 với V1SE đang deploy.

**Khối SE phải gộp kênh bằng `AvgPool2d` cỡ cố định.** `nn.AdaptiveAvgPool2d(1)` xuất ra `GlobalAveragePool` rồi thành `MEAN`, mà `MEAN` không có kernel esp-nn — 20 khối SE của anti-spoof tốn 217 ms vì đúng chỗ này. Khai cỡ cửa sổ bằng số thì ra `AVERAGE_POOL_2D`, có kernel. Cái giá là mỗi khối SE phải biết feature map của nó rộng bao nhiêu, tức phải suy từ kích thước đầu vào chứ không để mạng tự co giãn.

**ReLU và ReLU6 tốn thời gian như nhau, và bằng không.** Kernel conv của esp-nn nhận `activation_min` / `activation_max` rồi kẹp ngay trong vòng lặp assembly, nên hàm kích hoạt chỉ là một cặp số trên đầu ra conv, không phải một op riêng. Vì thế chọn giữa hai cái **không phải chuyện tốc độ** mà là chuyện lượng tử hoá:

| | Tốc độ | CLE (§3.7) | Dải activation |
|---|---|---|---|
| `PReLU` | **chậm**: op riêng, không có kernel esp-nn | ✅ thuần nhất dương | không chặn |
| `ReLU` | 0 | ✅ thuần nhất dương | không chặn trên |
| `ReLU6` | 0 | ❌ trần cố định phá tính thuần nhất | chặn ở 6 |

Mặc định là `ReLU6` vì dải bị chặn giúp INT8; nhưng nhánh nào cần CLE thì `ReLU` là lựa chọn duy nhất không mất tốc độ. Khai bằng `model.params.activation` ở config nhánh, để so được bằng số thay vì tranh luận. **Trên TFLM, run tự train không dùng `PReLU`** — nó tốn 42,3% thời gian của cả pipeline, đo ở `docs/measurements/latency.md`; bộ đối chứng TFLM của E9-T51 vẫn giữ PReLU của `0118` và `2106` để so đúng model đang deploy. **Trên ESP-DL thì ngược lại**: `PRelu` là một module có kernel, V1SE PReLU nguyên chạy 85,0 ms so với 81,8 ms của bản stem tách (trial 23/09), nên không có lý do gì để viết lại hàm kích hoạt của trọng số nhập.

Từng nhánh chọn gì:

| Nhánh | TFLM (đối chứng) | ESP-DL (deploy) | Vì sao |
|---|---|---|---|
| detection | `ReLU6` viết cứng trong `blocks.py` | cùng model | Không chạy CLE, dải chặn có lợi cho INT8 |
| anti-spoof | **PReLU nguyên** của `0118` (Q1, E9-T51) | **PReLU nguyên** của trọng số gốc | TFLM: **không chạy CLE** — đo 12/09 cho thấy nó làm EER sau INT8 tăng 53% (`measurements/antispoof` §32). Khối SE giữ **Sigmoid** gốc ở cả hai runtime. ESP-DL: PReLU nguyên giữ 61/62 mặt thật trên 87 khung OV5640 so với 59/62 của FP32 cùng hàm (trial 23/09); student tự train dùng `HardSigmoid` `ReLU6(x+3)/6` |
| recognition | **PReLU** của MobileFaceNet-ECA `2106` (Q1, E9-T51) | **PReLU** của MobileFaceNet-ECA nhập | w32 `1750` tự train, đối chứng TFLM trước E9-T51: CLE giữ được 15/48 cặp conv với `ReLU6`, 48/48 với `ReLU`. ESP-DL: hàm kích hoạt đi theo trọng số nhập |

### Lớp 2 — Huấn luyện

**Detect và recognition train từ khởi tạo ngẫu nhiên trên nhãn thật, không có teacher**
(`docs/adr/0002-bo-knowledge-distillation.md`) — detect `1616` chạy trên cả hai runtime, còn recog tự train không chạy trên runtime nào. **Recog chạy trên
ESP-DL nhập trọng số FRBench** (mục cuối của lớp này): cùng 1,20M tham số, bản train đủ số epoch
của FRBench hơn bản w64 tự train 10 epoch ở AgeDB TAR@1e-3 **0,841 so với 0,599** sau INT8, và
hơn bản w32 `1750` (đối chứng TFLM trước E9-T51) ở mọi bộ. **Nhánh chống giả distill từ trọng số nhập**
(`docs/adr/0003-distill-chong-gia-tu-trong-so-nhap.md`): mọi student train trên nhãn pool đều
chặn oan mặt thật của OV5640 vì nhãn CelebA-Spoof dạy phong cách ảnh, còn trọng số minivision
giữ trọn 62/62; teacher ấy tốt hơn mọi student nên có thứ để distill, và không dùng nhãn thì
confound không đi theo.

| Kỹ thuật | Chi tiết |
|---|---|
| **Task loss của từng nhánh** | Detect: cls + box + landmark trên prior dương. Anti-spoof: BCE hai lớp trên cặp crop. Recognition: ArcFace trên nhãn danh tính |
| **Quantization-friendly training** | Weight decay trên weight conv, clip activation, triệt outlier → phân bố hẹp, INT8 mất ít |
| **Augment mô phỏng OV5640** | Nhiễu Poisson-Gaussian, nén lại JPEG chất lượng 30–95, sai lệch cân bằng trắng, vignette, motion blur, ánh sáng ngược, phơi sáng. Mỗi nhóm một cổng `p=0,5`. Dải nén và phơi sáng từ `measurements/antispoof` §3, §9, §12; **dải nhiễu từ `measurements/antispoof` §24**: khung RGB565 thô ở gain 4× trần đo ra σ ≈ 3 trên thang 8 bit ở độ phân giải cảm biến, còn **σ 2,2–2,9 sau khi trung bình vùng về 81 px** như board làm, gần như không phụ thuộc mức sáng; nên `PHOTON_RANGE (8000, 16000)` và `READ_SIGMA_RANGE (1,5; 3,0)`, cho σ 1,7–3,2 ở mức 30 và 2,4–4,0 ở mức 230; dải cũ `(60, 600)` sinh σ 7–23, nặng hơn camera một bậc |
| **Anti-spoof: augment cắt crop** | Với `p = 0,15` cắt crop mặt về một tỉ lệ trong `[0.7, 1.0]` rồi dựng lại, **rút cùng một phân bố cho cả hai lớp**. Bắt buộc, xem mục dưới |

#### Công thức lấy mẫu của detect phải khớp kích thước đầu vào

Ở đầu vào 160×120, letterbox ép ảnh WIDER 1024 px xuống hệ số 0,156. Đo trên chính tập
train: **median khuôn mặt còn 2,9 px**, và **85,5% khuôn mặt nhỏ hơn một ô lưới stride-8**.
Hộp nhỏ hơn độ phân giải lưới thì không hồi quy được — đó là dạy nhiễu, không phải dạy mặt.

Hệ quả đo được với `LEVEL_RANGES` cũ `(0,32) (32,96) (96,∞)`:

| Tầng | Stride | % số mặt rơi vào | Prior dương |
|---|---|---|---|
| 0 | 8 | 98,8% | 5.860 |
| 1 | 16 | 1,2% | 917 |
| 2 | 32 | 0,0% | **0** |

Tầng 2 chưa từng nhận một mẫu dương nào: ba đầu ra, dùng thật một. Và phân bố lúc train
(median 2,9 px) lệch hẳn phân bố lúc chạy — kiosk nhìn **một** mặt ở 0,25–0,42 m, đo được
**38–57 px** ở đầu vào detect. Đây là lệch train/serve về kích thước, không phải chuyện
thiếu epoch.

**Công thức chốt, mọi ngưỡng lấy từ đo:**

| Tham số | Giá trị | Căn cứ |
|---|---|---|
| `crop_scale` | `[0.3, 1.0]` | Cắt vùng ngẫu nhiên rồi phóng về đầu vào. Median lên 13,6 px, p75 21 px, p90 34,8 px — chồng lên dải của kiosk |
| `min_face_px` | `8` | Đúng một ô lưới stride-8. Lọc **sau** khi crop, tại đúng độ phân giải đầu vào |
| `LEVEL_RANGES` | `(0,16) (16,48) (48,∞)` | Chia 61,1% / 33,6% / 5,3% trên phân bố sau augment |

Lọc sau crop chứ không lọc khỏi dataset: cùng một khuôn mặt được học khi rơi vào crop gần
và bỏ qua khi ảnh cắt xa. Lọc vĩnh viễn là dạy model rằng chỗ đó là nền.

Cái giá phải trả nằm ở §4.4.1: detect giờ **có** augment phóng to, nên nó phải đọc ảnh
gốc chứ không đọc bản resize sẵn.

#### Nghiệm thu detect đo trên miền nhánh này phục vụ

Ba số Easy/Med/Hard của YuNet ở §1.1 đo trên **ảnh WIDER ở độ phân giải gốc**. Dự án này
chạy 160×120. Lấy số của một kích thước đầu vào làm cổng nghiệm thu cho kích thước khác
là so hai phép đo khác nhau, và cổng đó không đạt được vì lý do vật lý chứ không vì train
kém.

Đo trên WIDER val sau khi letterbox về 160×120, trung vị cạnh khuôn mặt:

| Tập | Trung vị (px) |
|---|---|
| easy | 10,4 |
| medium | 7,1 |
| hard | **3,1** — 48,8% dưới 3 px |

Medium và Hard phần lớn là vệt vài pixel. Nâng đầu vào là đường duy nhất để với tới
chúng, và 🔬 arena ước tính chặn đường đó: 150 KB ở 160×120, 337 KB ở 240×180, 600 KB ở
320×240, so với 224 KB mà `arena_fast` được cấp ở SRAM nội (§3.8) — trong đó detect đã
dùng 189,6 KB đo thật. Detect chạy mỗi frame nên đẩy sang PSRAM là mất 22 ms mỗi frame.

**Miền phục vụ được định nghĩa bằng chính pipeline, không phải chọn cho dễ.** Camera đưa
khung **480×320** cho cả ba nhánh (§2.1). detect nhận toàn khung qua `letterbox_params()`
— hệ số `min(160/480, 120/320) = 0,3333`, đệm 6 px trên và dưới — còn spoof và recog
**cắt từ khung gốc ở tỉ lệ 1:1**. Hai kiểu lấy pixel khác nhau: detect thu nhỏ nên không
bao giờ thiếu, hai nhánh kia đòi pixel phải có sẵn.

Ràng buộc chặn là recognition: nó warp ra ô **113×113**, nên mặt phải rộng **≥ 113 px
trong khung camera**, tức **38 px ở đầu vào detect**. Dưới ngưỡng đó crop phải phóng to,
mà nội suy không thêm thông tin — nó thêm vệt mờ trơn, đúng thứ anti-spoof đọc thành kết
cấu. Bắt được cũng không dùng được ở khâu sau. Đó là biên, và nó là cổng.

**Cạnh mặt theo khoảng cách, đo trên board** (`docs/measurements/detection/measurements.md`):
`side ≈ 47,7 / d` px với `d` tính bằng mét. Suy ra ba mốc:

| Ngưỡng | Cần | Khoảng cách tối đa |
|---|---|---|
| **recog 113×113** | 113 px | **0,42 m** ← chặn cả pipeline |
| spoof 81×81 | 81 px | 0,59 m |
| detect bắt được ở conf 0,5 | ~56 px | 🔬 0,85 m |

**Dải làm việc chốt: 0,25–0,42 m.** Đầu xa do recognition chặn. Đầu gần không do model
nào chặn — mặt chỉ chiếm 87% cạnh ngắn khung hình ở 🔬 0,17 m, chỗ ngữ cảnh wide của
anti-spoof biến mất — nên 0,25 m là biên có dự phòng, đặt theo ToF chứ không theo model.

Hệ số `47,7` dựng từ hai khung ở 0,5 m và 0,95 m, mà **khoảng cách đo bằng mắt**, nên nó
mang sai số ±15%: dải recog thực nằm trong 0,36–0,48 m. Đo lại bằng thước là chốt cứng
được (E9-T24).

| Mốc | Ngưỡng | Đo bằng |
|---|---|---|
| Student FP32 | **AP ≥ 0,90** trên mặt ≥ 38 px | `eval.py`, cột `ge38px` |
| Student INT8 | sụt **< 1%** so với FP32 (§3.7) | `eval.py`, cột `ge38px` |
| Vận hành | recall **≥ 0,90** và **≤ 0,15** khung thừa mỗi ảnh, trên ảnh một mặt cỡ kiosk | `eval.py` |

Mặt dưới 38 px không tính đúng cũng không tính sai — dùng đúng luật ignore của kit, giống
cách Easy/Med/Hard là ba cách đọc một tập dự đoán. Tính chúng là dương tính giả sẽ thành
phạt model vì tìm ra mặt thật.

**Ba số WIDER chính thức vẫn báo cáo đủ, chỉ không dùng để chốt.** Bỏ chúng đi là giấu
điểm yếu; giữ chúng làm cổng là chốt nhánh bằng một phép đo nó không phục vụ. Báo cáo cả
hai, ghi rõ kích thước đầu vào của từng con số.

#### Nhánh anti-spoof chống đúng hai kiểu tấn công, và nói thẳng kiểu thứ ba nó không chống

Mọi quyết định phía dưới chỉ có nghĩa khi biết nhánh này đang chặn cái gì. Chốt phạm vi:

| Kiểu tấn công | Trong phạm vi | Có dữ liệu train | Chấm điểm ở |
|---|---|---|---|
| Ảnh in trên giấy, ảnh thẻ giơ trước camera | ✅ | CelebA-Spoof, NUAA | cổng APCER |
| Phát lại trên màn hình điện thoại / máy tính bảng | ✅ | CelebA-Spoof | cổng APCER |
| Mặt nạ 3D, silicone, latex | ❌ | **không có** | chỉ quan sát, trên Axon |

Hai kiểu đầu để lại dấu vết nhánh này đọc được: moiré, mép giấy, viền màn hình, ánh phản
đều trên một mặt phẳng. Mặt nạ 3D thì không — nó có chiều sâu thật, nên tín hiệu duy nhất
còn lại là kết cấu bề mặt, thứ mà một model 80×80 INT8 trên ESP32-S3 không đủ sức đọc.

**Đo Axon vẫn báo cáo, nhưng không được làm cổng.** Chốt một nhánh bằng phép đo không có
dữ liệu train tương ứng là chốt bằng may rủi: điểm tốt lên hay xấu đi đều không nói được
điều gì về thay đổi vừa làm. Kiosk đặt trong nhà, có người qua lại, nên một chiếc mặt nạ
silicone vừa đắt vừa dễ bị nhìn thấy — rủi ro còn lại này nhận là nhận, không vá bằng
augmentation bịa ra.

#### Trục thời gian: không dùng rPPG

Nhánh chống giả quyết trên **một khung**, và hai lỗ của nó đã đo được (`measurements/antispoof`
§41.8, ngưỡng 0,12): ảnh in cỡ vừa lọt 12/12, ảnh in khoét lỗ lọt 52%, mặt nạ giấy 3D lọt 83%,
mặt nạ latex lọt 99%. Lỗ thứ nhất đã đo bằng chính OV5640: một tấm ảnh thẻ in cầm tay qua được
file INT8 trên lock ở 18/41 khung (`measurements/antispoof` §46). Cổng độ nét bề mặt ở mục
"Cổng độ nét bề mặt" phía dưới đóng lỗ ấy trên một khung, không cần trục thời gian.

rPPG — da người sống đổi màu theo nhịp tim, giấy và mặt nạ thì không — **không vào kiosk**, vì
luồng chấm công chỉ cho người dùng đứng 1–2 s:
- Dưới 4 s, đỉnh mạch trên phổ nhoè ra gần phủ kín dải nhịp tim 45–180 bpm, nên SNR không quyết
  được: chính nhiễu trắng cũng có một nửa số cửa sổ 2 s không chấm được. Bắt người đứng yên
  4–6 s là đổi cả luồng chấm công.
- Ở cửa sổ dài hơn, video có sẵn cũng không tách được thật với giả: selfie cầm tay không cho ra
  mạch ngay cả ở mặt thật, nên phép đo trên PC không nói được gì về OV5640.

Số đo của cả hai điều ở `measurements/rppg`. Trục thời gian ở dạng vi chuyển động giữa các khung
(file nghiên cứu `docs/thesis/nghien-cuu-chong-gia-mao-ov5640.md` §10) vẫn để ngỏ: nó cần chuỗi
khung ở tốc độ video, thu trên board.

#### Một view: crop mặt 1,0×, ô vuông trượt cho lọt khung

Anti-spoof đọc **một** crop: ô vuông cạnh bằng cạnh dài của hộp mặt, đặt quanh tâm mặt,
**trượt** vào trong khung khi tâm mặt sát mép, và **thu lại** khi hộp mặt lớn hơn cạnh ngắn
khung hình. Không kéo giãn, không đệm. Ba lý do đo được (`measurements/antispoof` §12.5):
cắt theo biên rồi kéo về vuông làm méo mặt (ở cự ly gần hộp mất 74% diện tích, tỉ lệ cạnh
1,78); đệm phản chiếu là bịa nội dung, và model đọc nội dung bịa quanh mặt thành dấu tấn
công; trượt thay cho ép đặt giữa đưa 8 khung mặt lớn lệch tâm từ 2/8 lên 4/8 qua ngưỡng
0,90 và khung tệ nhất từ 0,0004 lên 0,9860. Mặt chiếm trên 87% cạnh ngắn khung thì crop bị
thu — đó là biên của nhánh và là việc của cảm biến khoảng cách (§2.3D), không phải của model.

**Vì sao không còn view ngữ cảnh 2,7×.** Nó được thiết kế để bắt mép giấy và viền màn hình
nằm ngoài mặt, và trong CelebA-Spoof nó bắt được — vì trong bộ đó mặt thật là ảnh sự kiện
studio còn mặt giả là người cầm ảnh trong phòng thường, nên "phòng thường" tự nó đã là nhãn.
Đo trên 111 khung camera thật (`measurements/antispoof` §22): mặt thật đứng trước cửa gỗ
được chấm 0,20 khi thấy cả nền và **0,98 khi chỉ nhìn mặt**; ghép mặt đó lên nền tường
trắng thì lên 0,80, ghép mặt đang qua 0,97 lên nền cửa gỗ thì rớt 0,22. Quét tỉ lệ ngữ cảnh
1,0–2,7× không có mốc nào giữ được cả năm nhóm mặt thật; hoán nền lúc train cũng không kéo
được cơ chế đó đi. Nhánh ngữ cảnh vì thế là nguồn của đường tắt, không phải của tín hiệu,
và kiosk đứng trong đúng loại phòng mà nó gọi là tấn công.

Ba ràng buộc đi kèm:

- **Prep, eval và firmware dựng crop bằng một luật.** `fitted_box` bên `ml/` và `fitted()`
  trong `ai_engine/src/antispoof/preproc.cpp` là cùng một phép; lệch hai bên là model đọc ở
  kiosk một hình học khác thứ nó được train.
- **Tỉ lệ thật đạt được ghi vào từng record** (`wide_scale` trong shard, giờ đọc là tỉ lệ ô
  vuông còn dựng được so với hộp mặt), vì không có nó thì không kiểm được vùng cắt cụt mà
  mục dưới nói tới.
- **Đổi cách dựng thì shard hết giá trị**: sinh lại shard rồi train lại là bắt buộc.

`minifasnet_v2_se` nhận thêm `views: wide`: một backbone width 32 đọc **riêng** view ngữ cảnh 2,7×
của shard, 81×81 (lẻ, không PAD), ba lớp `[sống, phát lại, in]`. Nó được **distill** từ run nhập
(ADR-0003), không train trên nhãn: `configs/antispoof/minifasnet_distill.yaml` đặt
`loss.name: antispoof_distill`, `loss.teacher_run` trỏ run `20260916-0728_f20a94a_ec4799` (PReLU
gốc, float, host), `loss.temperature`; `train.py` nạp teacher đóng băng, thu view về 80×80 cho nó
và đưa logit của nó vào `SpoofBatch.teacher_logits`; `losses/distill_loss.py` tính KL·T². Ảnh
của cả pool là đầu vào, nhãn không đọc. Augment theo view wide: `crop_scale_range` 1,2–2,7 với
xác suất 0,5 vì board kẹp khung khi mặt gần, `occlusion` nhẹ (0,15; 10–25% cạnh) để không che
mất vành ngữ cảnh, `chroma: false`, và **`photometric_probability: 0`**: đo trên chính pipeline
train, khối nhiễu/mờ/phơi sáng làm teacher gọi 59% mặt thật là giả so với 20% trên ảnh sạch,
trong khi năm augment còn lại không đổi phán quyết của nó (`measurements.md` §41.10); distill
là học hàm của teacher trên miền cần dùng, không phải dạy nó "mờ là giả".

`train_split` chọn theo **dải crop**, không theo tỉ lệ tấn công, vì nhãn không đọc. `fitted()` kẹp ô
vuông vào khung nên scale đạt được phụ thuộc cỡ mặt: trên board mặt thật đứng ở 2,0–2,7× còn khung
giả ở 0,8–1,7×. Chỉ CelebA có ảnh đủ rộng (39% mẫu ≥ 2,0×), các nguồn khác đã là crop mặt sẵn nên
không bao giờ vượt 1,4×; mà loader cấp một slot luồng mỗi thư mục nên split 16 slot pha loãng CelebA
còn 1/16 và chỉ phủ 13% dải mặt thật của board. `CelebA ×6 + unique_live + unique_replay` đưa con số
ấy lên 28%, trần của pool là 29% (`measurements.md` §41.10).

Và scale phải **phủ đều cả dải**, không chỉ một góc: board chạy 0,76–2,69× tuỳ cự ly người đứng.
`crop_scale` cũ bốc đều trên dải rồi kẹp, nên ảnh rộng dồn về trần của nó và sàn 1,2 không chạm dải
khung giả; `SpoofShardDataset.scale_target()` bốc trong đúng khoảng từng ảnh có với số mũ
`crop_scale_bias`, và `[0,75; 2,7]` với `bias: 4` cho mọi ô rộng 0,3× đều có ≥ 6% mẫu. Lợi ích đo
được là student thấy **ảnh giả ở mọi cự ly**, kể cả dải xa mà 25 khung giả của board chưa có; thứ nó
**không** sửa được là lệch phân bố scale giữa hai lớp của chính bộ đo, việc ấy cần đòn tấn công chụp
ở xa. Chọn checkpoint bằng **KL trên val**, không bằng EER pool.
Nghiệm thu bằng bảng bốn dòng cùng thước 87 khung INT8 + tập lớn + `bench_ai`: teacher, bản
nhập stem tách, student distill, student cũ `0107`. Kết quả 16/09: student
`20260916-1109` giữ **62/62**, chặn **25/25**, khe 49 nấc INT8 so với 53 của bản nhập, chạy
**234 ms thay vì 535** và dùng **423 KB arena thay vì 744**, bộ op toàn esp-nn không PAD
(ADR-0003, `measurements.md` §42). Chỗ nó thua là ảnh in, và phép lọc thông thấp chốt nguyên nhân là
trần năng lực của width 32 chứ không phải dữ liệu hay hiệu chuẩn. **Thử trực tiếp 17/09 trên board,
student cho qua mọi đòn giấy** — tờ tiền, ảnh in, thẻ — trong khi bản nhập chặn 15/15 lượt
(`measurements.md` §43); bộ 25 khung giả của board toàn đòn màn hình nên 25/25 chưa từng đo giấy.
Vì thế student **rời `models.lock.json`** và giữ vai phương án nhẹ; model nhánh là **V1SE nhập**
(mục dưới, ADR-0004).

Đường xuất của nhánh có một bước **căn bias** tuỳ chọn: `eval.py --calibrate-live-bias` cộng một
hằng số vào logit lớp sống rồi gấp vào bias của lớp phân loại (`classifier.bias` hay `prob.bias`,
model nhập cần `prob_bias: true`), giữ bản gốc ở `ckpt/best.uncalibrated.pth`. Phép cộng hằng số
không đổi thứ tự nên không khung nào đổi phán quyết và khe logit giữ nguyên; nó chỉ dịch điểm vận
hành về giữa cửa sổ của **bộ căn**. Vì thế bộ căn quyết định tất cả: nó phải gồm đúng những khung
kiosk sẽ chấm (qua `square_fits` và `face_min_px`) và phía giả phải có đòn khó nhất định chống. Bộ
87 khung hiện có chỉ có màn hình kề ống kính ở phía giả, nên hằng số nó sinh ra đẩy tờ tiền lên trên
0,5 (`measurements.md` §43.7); student cần căn (cửa sổ 19‰ trước, 320‰ sau), V1SE **không** căn (hằng
số 0) vì 500‰ đã nằm giữa tiền và mặt thật ở thang gốc. `live_min` là **500‰** cho mọi đời model.

#### Trọng số nhập từ Silent-Face-Anti-Spoofing, đọc crop ngữ cảnh 2,7×

Port `minifasnet_v2` dựng cả hai kiến trúc minivision-ai theo tên bảng kênh: `keep: 1.8M_` là
MiniFASNetV2 (không SE, trọng số `2.7_80x80_MiniFASNetV2.pth`, sha256 bắt đầu `a5eb02e1843f19b5`),
`keep: 1.8M` cộng `squeeze_excite: true` là **MiniFASNetV1SE** (trọng số
`4_0_0_80x80_MiniFASNetV1SE.pth`, sha256 bắt đầu `84ee1d37d96894d5`), cả hai Apache-2.0 từ kho
Silent-Face-Anti-Spoofing; `import_minifasnet.py --source` còn nhận trọng số facenox (MiniFASNetV2-SE
128 px, CelebA-Spoof) để đối chứng. Chúng **không train trên pool của dự án**; giá trị nằm đúng ở đó.
**V1SE là model của nhánh** từ 18/09 (ADR-0004), trên cả hai runtime: cùng 87 khung và cùng đường tối ưu,
nó giữ khe INT8 +0,559 so với +0,365 của V2, chặn ảnh in cỡ vừa 12/12 nơi V2 sau đổi ReLU còn 0–1/12,
và chỉ tốn thêm 46 ms cho ba khối SE (`measurements/antispoof` §43.4–43.5). Phần dưới đây viết cho
V2 lúc nhập lần đầu; phép tách stem, gấp tiền xử lý và bộ op áp y nguyên cho V1SE, thêm `LOGISTIC`
×3 và `MEAN` ×3 của SE.

**Vì sao 2,7× đúng với model này mà sai với model train trên CelebA (`measurements/antispoof` §22).** Mục ấy đo model
train trên CelebA-Spoof, nơi mặt thật là ảnh sự kiện studio còn mặt giả là người cầm ảnh
trong phòng thường: "phòng thường" trở thành nhãn, và view ngữ cảnh học đúng đường tắt ấy.
Kết luận đó là về **dữ liệu train**, không phải về ngữ cảnh. Trọng số minivision train trên
bộ riêng không mang confound này. Đo trên 85 khung OV5640 (64 thật, 21 giả, 6 phiên, gồm cả
nền cửa gỗ của `measurements/antispoof` §22), cắt bằng chính `fitted()` của firmware ở 2,7× và lấy mẫu lại trung bình
vùng như board:

| kích hoạt | AUC | p5 thật − p95 giả | bắt giả ở 3 thật bị chặn | thật bị loại khi chặn hết giả |
|---|---|---|---|---|
| PReLU (gốc) | **1,0000** | **+0,468** | 21/21 | **0/64** |
| ReLU (thay) | 0,9978 | +0,200 | 21/21 | 3/64 |
| **ReLU, `stem: split_prelu`**, INT8 trên 87 khung | **1,0000** | **+0,368** | 25/25 | **0/62** |

Cùng model ở crop 1,0× của mục trên: AUC 0,9241, khe −0,041, 21/64 thật bị loại. Tín hiệu
nằm ở vành ngữ cảnh — viền máy, tay cầm, mép màn — không ở da mặt.

**Ba khác biệt tiền xử lý gấp vào trọng số, không viết vào code chạy.** Upstream đọc BGR
thang 0–255 và xuất `[in, sống, phát lại]`; `import_minifasnet.py` đảo trục kênh vào và nhân
255 vào `conv1` để model nhận RGB thang `[0,1]` đúng như `to_tensor` và `Quantizer(0, 255)`
sẵn có, và hoán vị hàng của `prob` thành `[sống, phát lại, in]` để `LIVE = 0` giữ nguyên ở
cả `ml/` lẫn `kLive` của firmware. Nhãn 1 của pool rơi vào lớp phát lại, đúng đòn của bộ này.

**Bộ op, đối chiếu với §3 lớp 1.** Đồ thị gốc mang `PRelu ×33`, `PAD ×4` và một chuỗi flatten
động `Shape→Gather→Concat→Reshape`. PReLU bị §3 cấm và `latency.md` đo tốn 37–49% thời gian;
`activation: relu` trong config bỏ nó. Chuỗi flatten thay bằng `Reshape` tĩnh, batch ghim 1.
`PAD ×4` **giữ lại**: map 80→40→20→10→5 chẵn ở mọi stride-2, mà `conv_6_dw` là kernel 5×5 trên
map 5×5 nên đổi 80→81 là đổi hình dạng trọng số. Resolver antispoof đăng ký thêm `PAD`; bốn PAD đo trên board tốn 33 ms, 6,7% thời gian spoof (`latency.md` §9).

**Ba mặt thật ReLU đánh mất nằm ở một lớp.** Đổi từng lớp PReLU sang ReLU một mình trên 87 khung
board: 32 lớp không làm rơi mặt nào, riêng `conv1` (hệ số trung vị |a| 0,133, max 0,587, 66% âm)
làm rơi 8/62; giữ PReLU đúng ở `conv1` và ReLU 32 lớp còn lại giữ **0/62**, khe +0,423. Vì
PReLU(t) = ReLU(t) − a·ReLU(−t) và lớp kế tiếp `conv2_dw` là depthwise **tuyến tính theo kênh**,
hàm ấy viết lại **chính xác** bằng op esp-nn: `stem: split_prelu` dựng hai nhánh
`conv_pos = ReLU(BN₁(W·x))`, `conv_neg = ReLU(−BN₁(W·x))` (trọng số −W, BN đảo dấu), rồi
`act(BN₂(DW_w(conv_pos)) + DW_{−a·γ₂/σ₂·w}(conv_neg))` — thêm một `CONV_2D` 1,4 MMAC, một
`DEPTHWISE_CONV_2D` 0,5 MMAC và một `ADD`, không có `PRELU`. Importer gấp các hệ số vào trọng số
và kiểm parity với bản PReLU-ở-conv1 trước khi ghi run. Đây là đường của nhánh trên **TFLM**;
bản ReLU trơn giữ lại làm đối chứng. Trên **ESP-DL** không cần viết lại gì: `PRelu` có kernel,
nên run PReLU nguyên `0118` đi thẳng lên lock (ADR-0005).

**Hai run, một nút.** `import_minifasnet.py` viết run đúng cấu trúc §4.2 — `config.resolved.yaml`,
`split.lock`, `env.txt`, `ckpt/{best,last}.pth` ở định dạng checkpoint của `Trainer` — nên
`30_quantize.sh`, `update_lock.py` và `21_train_spoof.sh train.resume=` chạy như với mọi run.
Cờ `activation` cho ra hai run; latency và số đo INT8 trên board quyết định run nào lên
`models.lock.json`. Nếu ReLU giữ 3 mặt thật bị loại sau INT8 thì fine-tune ngắn từ chính
run ấy là bước kế tiếp, không phải train lại từ đầu.

**Ràng buộc của `measurements/antispoof` §22 vẫn đứng nguyên cho `minifasnet_v2_se`**: model đó train trên pool này và
vẫn đọc 1,0×. Hai model, hai crop, cùng một `fitted()`; `kFaceScale` trong `preproc.cpp` đi theo
model đang nạp.

#### Cổng độ nét bề mặt: dấu hiệu thứ hai, tính không cần model

**Model đọc vành ngữ cảnh, nên một tấm ảnh in cầm tay là chỗ nó mù.** Đo 06/12 trên 41 khung
OV5640 của một tấm ảnh thẻ in giấy bóng giơ trước kiosk (`measurements/antispoof` §46): file INT8
trên lock chấm điểm sống từ 0,000 tới 0,994 tuỳ tư thế giơ, và 18 khung đạt `live_min`. Trong 26
khung qua được cổng cỡ mặt và cổng ô vuông của §4.5.5d thì 11 khung đạt. Nâng `live_min` không đóng
được lỗ này: các khung lọt đứng ở 0,81–0,99, ngang mặt thật.

**Độ nét bề mặt là một con số của chính ô mặt, không của model.** `face_surface()` trong
`preproc.cpp` lấy ô vuông 1,0× của hộp mặt bằng đúng `fitted()` mà crop của model dùng, lấy mẫu
trung bình vùng về lưới 81×81, đổi mỗi ô sang độ chói `Y = 77·R + 150·G + 29·B`, rồi trả về

```
độ nét = trung bình |Y trên + Y dưới + Y trái + Y phải − 4·Y| trên 79×79 ô trong
         ─────────────────────────────────────────────────────────────────────
                        trung bình của Y trên cả 81×81 ô
```

Tử số là lượng chi tiết mịn của bề mặt; mẫu số đưa nó về cùng thang độ sáng. Phơi sáng hay gain nhân
cả hai lên như nhau nên con số không đổi. Một tấm ảnh chụp lại sát ống kính thì vừa mất chi tiết vì
ngoài tiêu cự, vừa bị một lớp sáng phủ đều làm nhạt đi, và lớp sáng ấy tăng mẫu số mà không thêm gì
vào tử số: cả hai đều kéo con số xuống. **Mẫu số là trung bình chứ không phải độ lệch chuẩn**: chia
cho độ lệch chuẩn thì ảnh càng nhạt con số càng bị kéo lên, và trên cùng 128 khung dưới đây nó để
mặt thật thấp nhất qua cổng kiosk (0,128) sát ngay ảnh in cao nhất (0,126), còn trên kiosk thì cho
qua 5 trong 73 khung ảnh in đạt `live_min` (`measurements/antispoof` §46.6).

Mọi phép cộng là số nguyên cho tới phép chia cuối, nên `postproc/preproc.py` và `preproc.cpp` ra
cùng một số; ca vàng `antispoof/preproc` mang số ấy và `test_apps/parity` so trên board. Lưới 81×81
là lưới của file nghiên cứu (`docs/thesis/nghien-cuu-chong-gia-mao-ov5640.md` §3), nơi lượng chi tiết
này được đo lần đầu trên đòn màn hình.

| 128 khung OV5640 có mặt | Số khung | Độ nét: thấp nhất · trung vị · cao nhất | Đạt `live_min` |
|---|---:|---|---:|
| Mặt thật (`test_device`) | 62 | 0,071 · 0,111 · 0,208 | 59 |
| Màn hình điện thoại (`test_device`) | 25 | 0,042 · 0,051 · 0,066 | 0 |
| Ảnh thẻ in (`anhthe0612`, `anhthe0612b`) | 41 | 0,015 · 0,026 · 0,034 | 18 |

**Một khung qua bước chống giả khi đạt cả hai sàn: `live ≥ live_min` và `độ nét ≥ surface_min`.**
Sàn `surface_min` là **45‰**. Model chặn cả 25 khung màn hình; sàn độ nét chặn cả 41 khung ảnh in,
trong đó có 18 khung model cho qua:

| Luật | Mặt thật giữ | Qua cổng kiosk | Ảnh in lọt | Màn hình lọt |
|---|---:|---:|---:|---:|
| Chỉ `live_min` 500‰ | 59/62 | 46/48 | 18/41 | 0/25 |
| `live_min` 500‰ và `surface_min` 45‰ | 59/62 | 46/48 | **0/41** | 0/25 |

Sàn độ nét không làm mất thêm khung mặt thật nào: ba khung mất là ba khung model đã loại.

**Sàn đặt theo số đo trên chính kiosk, lệch về phía mặt thật.** Bản `bench` có cổng này chạy trên
kiosk, trong cùng một phòng và một buổi (`measurements/antispoof` §46.9): 31 khung của tấm ảnh in
đo cao nhất 0,038 và đều bị từ chối, ba lượt mặt thật khớp ở 0,087, 0,062 và 0,059, hai lượt thấp
là lúc đứng sát với hộp mặt cao từ 200 px. 45‰ cách phía ảnh in 1,18 lần và phía mặt thật 1,31
lần. Phần rộng hơn dành cho mặt thật vì gain thấp thì cả hai phía cùng đọc thấp xuống, nên ban
ngày phía cần khoảng trống là người đứng sát chứ không phải tấm ảnh. Lần trượt
sàn độ nét đếm chung với lần trượt `live_min` vào `kSpoofTries` (§4.5.5d), nên một khung nhoè của
người thật chỉ tốn một nhịp thử lại.

**Sàn là ngưỡng vận hành của máy, không phải của model.** Nó đo ống kính và lưới lấy mẫu chứ không
đo trọng số, nên không nằm trong ảnh model: NVS `vision/surface_min` (‰), gieo từ `Kconfig`
`VISION_SEED_SURFACE_MIN_PERMILLE` (§4.9, §6.2.1). Sàn 0 tắt cổng.

**Giới hạn của số đo, chốt lại ở E8-T12.** Bộ ảnh in là một tấm, một người, một phòng, một buổi
tối, sàn chọn trên chính các khung này, và lần thử trên kiosk không có nhãn từng lượt. 🔬 Nhiễu cảm
biến cộng thẳng vào tử số (trên mặt thật, tương quan giữa gain và độ nét là +0,50), nên trong phòng
rất tối một tấm ảnh in có thể đọc cao hơn số ở đây. 🔬 Mặt thật đứng sát dưới ánh sáng mạnh chưa
đo: phiên sáng nhất đang có (gain 35–45) đứng ở 0,071–0,083, thấp nhất trong sáu phiên. 🔬 Ảnh in to bằng mặt thật giơ ở cự ly đứng chấm nằm trong tiêu cự nên qua được sàn này; với
đòn ấy chỉ còn model. 🔬 Thời gian tính trên board chưa đo.

**Sàn này chặn ảnh nhạt và mờ, không chặn mọi tờ giấy.** Chân dung khắc trên một tờ tiền polymer giơ
trước kiosk qua được cả hai sàn ở 49 trong 74 phán quyết: model chấm nó 0,93–1,00 và độ nét của nó
đứng ở 0,039–0,052 trên kiosk, tới 0,058 trên khung thô, sát mặt thật thấp nhất 0,059
(`measurements/antispoof` §46.10). Không sàn nào tách được hai nhóm ấy, nên một đòn giấy nét và
tương phản cao là lỗ còn mở của nhánh (E9-T54). VL53L1X không đóng được lỗ này: nó đọc trường trống
khi tờ tiền hay tấm ảnh nằm trước ống kính, nên không suy ra được kích thước thật của khuôn mặt.

#### Hộp mặt phải đến từ detector, không từ chú thích của dataset

Dùng chung một hàm cắt là chưa đủ nếu hai bên đưa vào **hai hộp khác nhau**. CelebA-Spoof
ship sẵn cột `Bbox` do người gán nhãn vẽ, còn kiosk chỉ có hộp YuNet trả về. Đo hai hộp trên
cùng 759 ảnh gốc, cùng hệ toạ độ pixel:

| So YuNet với `Bbox` | Trung vị | p90 |
|---|---|---|
| Tỉ lệ cạnh | **1,049** | 1,330 |
| Xê dịch tâm | **3,0%** cạnh hộp | — |
| Tỉ lệ ảnh lệch tâm quá 2% | **73,8%** | |

Riêng tỉ lệ cạnh đo lại được trên 8.782 bản ghi shard bằng `wide_scale` — với bản ghi bị khung
hình cắt cụt thì `wide_scale` chính là `min(W,H)/cạnh mặt`, nên thương của hai bản dựng khử
hết phần còn lại: trung vị **1,029**, p10 0,939, p90 1,124, và **77,4%** số hộp lệch quá 2%.

Hộp detector to hơn vài phần trăm và lệch tâm 3%. Nghe nhỏ, nhưng model mất **15% số khung**
chỉ vì xê dịch 2% (mục dưới), nên đây là một độ lệch hệ thống trên **mọi** crop nó từng học.

**Chốt: shard dựng bằng hộp của nhánh detect, không dùng cột chú thích.** `xdomain_crop.py`
đã theo đúng luật này cho NUAA và Axon; tập train chính phải theo cùng. Ảnh nào detector
không thấy mặt thì bỏ, vì kiosk cũng sẽ không thấy — đo được 0,28% số ảnh, và tỉ lệ hai lớp
gần như không đổi (1,884 → 1,877), nên phép bỏ này không kéo theo lệch cân bằng nhãn.

**Hệ quả về thứ tự chạy:** `01_prepare_interim.sh` nhánh antispoof từ đây cần một checkpoint
detection đã train xong, nên nó không còn chạy được trên một bản clone trắng. Số thứ tự của
script vẫn là thứ tự chạy cho từng nhánh, nhưng riêng antispoof thì `20_train_det.sh` phải
xong trước. Đường dẫn checkpoint khai ở `configs/common/paths.yaml`
theo §4.9, không gõ thẳng vào script.

#### Model dựa vào mặt nằm đúng chỗ, nên hộp rung là phải dạy

Xê dịch hộp mặt rồi chấm lại 44 khung mặt thật đang đạt 0,99:

| Xê dịch | 0% | 2% | 5% | 10% |
|---|---|---|---|---|
| Tỉ lệ qua ngưỡng 0,90 | 100% | **85%** | 77% | 72% |
| Phân vị 10 của điểm | 0,93 | 0,87 | **0,50** | 0,09 |

Detector rung vài phần trăm giữa hai khung liên tiếp, nhất là khi người dùng đang xoay đầu
hoặc bước tới. Trong khi đó **mọi mẫu train đều có mặt nằm chính giữa crop** — không phép
augment nào tịnh tiến nó.

**Chốt: rút một vector tịnh tiến cho hộp mặt trước khi cắt, cùng phân bố cho cả hai lớp, có
cổng xác suất.** Biên độ lấy theo mức detector thật sự rung, không lấy tròn: ±10% cạnh hộp
phủ được cả phần lệch hệ thống giữa hai quy ước hộp ở mục trên.

#### Tỉ lệ crop tương quan với nhãn, nên phải cắt ngẫu nhiên cho cả hai lớp

Trong CelebA-Spoof, ảnh tấn công bị giơ xa hơn mặt người, nên tỉ lệ ô vuông còn dựng được
**tương quan thẳng với nhãn**. Đếm trên 3.000 bản ghi train:

| Tỉ lệ ô vuông so với hộp mặt | Số mẫu | Mặt thật | Tấn công |
|---|---|---|---|
| **< 1,0** — crop ngắn hơn hộp mặt | 309 | **0** | **309** |
| ≥ 1,0 | 2.691 | 835 | 1.856 |

Dưới 1,0 là **dự đoán hoàn hảo**: không một mặt thật nào rơi vào đó. Model học đúng thứ
được dạy — *cắt cụt ⇒ tấn công* — và đường tắt ấy nổ mỗi lần người dùng lại gần, vì khi mặt
lớn hơn cạnh ngắn khung thì crop mặt cũng bị thu đúng như thế.

Phép augment này chỉ **thu nhỏ** crop có sẵn — không có cách nào bịa thêm phần khung hình
mà ảnh gốc không chứa. Nó vì thế **một chiều**, và một phép một chiều **bắt buộc phải có
cổng xác suất**: không có cổng thì mọi mẫu đều bị đẩy về một phía và tập train thôi không
còn chứa điều kiện lúc suy luận (đo ở `measurements/antispoof` §15).

**Chốt: mỗi mẫu có xác suất `p = 0,15` được cắt crop mặt về một tỉ lệ trong `[0.7, 1.0]`;
85% còn lại giữ nguyên.** Rút từ cùng một phân bố cho cả live lẫn spoof — đó là toàn bộ mục
đích, vì khi hai lớp cùng gặp vùng cắt cụt thì tỉ lệ hết mang thông tin về nhãn. Cận dưới
0,7 là vùng mặt thật ở cự ly gần thật sự rơi vào: 🔬 tám khung điện thoại đo được 0,70–0,98,
và đuôi dưới của chính tập train chạm 0,74.

Ba điều kiện để phép augment này có nghĩa:

- **Chỉ áp lúc train.** Val và test giữ nguyên tỉ lệ thật.
- **Ghi tỉ lệ đã rút vào batch**, không phải tỉ lệ gốc của record.
- Ràng buộc "không kéo giãn, không đệm" ở mục trên không được phép lách qua đường augment.

#### Nhánh tight phải học phơi sáng, nếu không nó đọc độ sáng thay cho kết cấu

Nhánh tight đọc crop 1,0× và tách mặt thật khỏi bản in bằng **kết cấu bề mặt**: lỗ chân
lông, độ bóng của da, vân moiré của màn hình. Kết cấu là đại lượng cục bộ, không phụ thuộc
mức sáng chung của khung.

**Nhưng kết cấu không sống sót qua phép thu về 81×81, và dấu của nó đổi theo ống kính.**
Đo 13/09 trên ba miền (`measurements/antispoof` §38): năng lượng tần số cao cho AUC 0,86
trên khung OV5640 nhưng **0,10** trên `phone_eval` — màn hình chụp lại bằng camera điện
thoại sinh moiré nên tấn công *nhiều* tần số cao hơn mặt thật, còn qua ống kính mềm của
OV5640 thì tấn công *ít* hơn. Mọi đặc trưng kết cấu đo được đều đổi dấu như vậy, nên học
kết cấu là học đặc tính của một chuỗi ống kính. Và mặt 195 px của một bản sao lẫn mặt
150 px của người thật đều bị thu về 81×81 trước khi model nhìn: vi cấu trúc mà mắt người
dùng để phân biệt **đã mất trước lớp conv đầu tiên**.

**Thứ sống sót là màu.** Cùng phép quét ấy, `sat_mean` (độ bão hoà trung bình của crop) giữ
**cùng một dấu trên cả ba miền** — AUC 0,8548 trên chính phân bố train CelebA-Spoof, 1,0000
trên `phone_eval`, 0,9829 trên OV5640 — và `chroma_hp` cho 0,71 / 0,91 / 0,91. Cả hai là
thống kê **tần số thấp** nên phép thu nhỏ không xoá được. Lý do vật lý: một bản sao đi qua
**hai lần đường màu** — màn hình hoặc mực in, rồi cảm biến — và mỗi lần bóp dải màu, nên da
mất bão hoà. Đây là dấu hiệu nhánh tight phải dựa vào ở độ phân giải này, không phải kết cấu.

**Chuỗi augment bóp dấu hiệu ấy, nhưng nới nó ra thì hỏng.** `photometric` đổi `contrast`
trong 0,50–1,50 và cân bằng trắng từng kênh trong 0,86–1,16; đo trên 2.000 bản ghi val, AUC
của `sat_mean` tụt **0,8609 → 0,7185** sau augment. Thu hẹp hai dải ấy đã **chạy thử và bị
bác** (`measurements/antispoof` §39): AUC rơi ở **cả ba miền**, riêng `phone_eval` sập 0,9838 → 0,5353 với hai phần ba
nhóm mặt thật không qua nổi ngưỡng nào — dải rộng ấy **đang mua sự bền vững** chứ không chôn
dấu hiệu. Đường còn lại là **kênh sắc độ thứ tư**: ngoài R, G, B thì đầu vào mang thêm
`S = (max − min) / max` tính trên từng điểm, **sau** toàn bộ augment — model ở suy luận cũng
chỉ có ảnh cảm biến đã qua đường quang học của nó, nên train phải nhìn đúng thứ đó. Một mạng
tích chập **không tự tính được** `max` và `min` trên trục kênh: hai phép ấy phi tuyến theo
kênh, còn conv thì tuyến tính rồi mới ReLU, nên đại lượng này phải được **đưa vào**, không
phải được **hy vọng học ra**. Giá: `stem` nhận 4 kênh thay vì 3, tức thêm đúng một hàng trọng
số ở lớp đầu — arena không đổi, 234 ms không đổi, 81×81 không đổi; `ai_engine/src/antispoof/
preproc.cpp` ghi thêm một kênh vào tensor đầu vào cùng lúc nó ghi ba kênh kia. `measurements/antispoof` §39 bác việc
**nới lỏng augment**, không nói gì về việc **đưa thẳng đại lượng vào**, nên đây là hai phép
thử khác nhau. **Không** chốt độ
bão hoà thành cổng cứng: trên OV5640 hai lớp chồng ở 0,282–0,413 và biên chỉ 1,7%, nên cổng
ấy chặn đúng một tấm ảnh chứ không chặn được một loại tấn công (`measurements/antispoof` §38.3).

Đo trên checkpoint chưa có augment quang học, làm tối và bẹt tương phản chính những
khung nó đang chấm đúng:

| Biến đổi | Mặt thật, một cánh tay | Mặt thật, sát camera | Ảnh thẻ |
|---|---|---|---|
| Nguyên bản | 0,9999 | 0,9963 | 0,0025 |
| Tối 15%, tương phản 80% | **0,0262** | **0,0594** | 0,0001 |
| Tối 30%, tương phản 65% | 0,0066 | 0,0289 | 0,0001 |

**Tối 15% là ngưỡng mắt người gần như không thấy, mà điểm rơi từ 0,9999 xuống 0,026.** Đó
là bằng chứng nhánh tight không đọc kết cấu như thiết kế — nó bám vào **độ sáng và tương
phản tuyệt đối**. Mẫu tấn công gần như không đổi, nên phép biến đổi này chỉ phá một lớp.

Chế độ hỏng ngoài đời khớp đúng: người đứng trước tường trắng hoặc cửa sổ thì máy đo sáng
bám theo nền, kéo khuôn mặt thiếu sáng và mất tương phản, và model gọi mặt thật là tấn
công. Chiều ngược lại cũng vậy — màn hình tự phát sáng cho khuôn mặt phơi sáng đẹp, nên
một đòn replay ở xa lại được đọc là thật.

CelebA-Spoof không dạy được điều này: nó quay live và spoof trong cùng những căn phòng với
cùng cách đặt sáng, nên mức sáng gần như không đổi trong tập.

**Chốt: augment phơi sáng là bắt buộc cho nhánh anti-spoof**, cùng hạng với augment nén.
Rút một hệ số phơi sáng và một hệ số tương phản, áp cho crop mặt. Dải phải trùm được vùng đã đo ra lỗi, tức xuống tới 0,55 phơi
sáng và 0,50 tương phản, đồng thời phủ cả phía dư sáng.

Cận trên phải **đối xứng trong log** với cận dưới: `1 / 0,55 = 1,82` nên gain dừng ở **1,80**,
và `1 / 0,50 = 2,00` nhưng tương phản dừng ở **1,50** vì trên mức đó ảnh bẹt về hai cực. Một
dải lệch về phía tối không mở rộng tập train mà **dời** nó, và cái bị mất là đuôi cháy sáng:

| Tỉ lệ mẫu có nền cháy sáng quá 4% | |
|---|---|
| Shard gốc | 14,4% |
| Sau augment dải lệch `(0,55; 1,25)` | **4,8%** |
| Sau augment dải đối xứng `(0,55; 1,80)` | 14,0% |
| Khung kiosk thật | **~35%** |

Nền cháy sáng có tương quan **−0,724** với điểm — mạnh gấp đôi mọi đặc trưng khác đo được —
nên đuôi này không phải chi tiết bỏ qua được.

#### `backlight` mô phỏng nền, mà nhánh một backbone không nhìn thấy nền

Đo 14/09 trên 64 khung mặt thật của OV5640: lấy dải p5–p95 của bốn đại lượng (độ nét, bão hoà,
độ sáng, tương phản) làm đích, rồi hỏi **bao nhiêu phần trăm mẫu train rơi vào đúng dải ấy**.
Đây là độ **phủ**, không phải khoảng cách giữa hai trung vị — augment có nhiệm vụ nới rộng để
trùm lấy thiết bị, chứ không phải dời phân bố tới đó.

| Thao tác trong `photometric` | Phủ | So với tắt hết |
|---|---|---|
| tắt hết | 53,0% | — |
| nhoè chuyển động | **62,8%** | **+9,8** |
| vignette | **59,2%** | **+6,2** |
| cân bằng trắng | 52,8% | −0,3 |
| nhiễu cảm biến | 50,8% | −2,2 |
| tương phản | 46,0% | −7,0 |
| phơi sáng | 41,7% | −11,3 |
| **ánh ngược** | **33,3%** | **−19,7** |
| bật hết | 32,8% | −20,2 |
| **bật hết trừ ánh ngược** | **44,5%** | thu lại **11,7 điểm** |

**Cả chuỗi augment đang phủ thiết bị kém hơn là không augment gì** (43,5% so với 53,0% khi đo ở
mức cổng), và `backlight` một mình gánh hơn nửa khoản lỗ.

Lý do không nằm ở dải số mà ở chỗ nó mô phỏng sai vật: `backlight` kéo một bên khung **về phía
trắng** để giả cảnh ngược sáng, nhưng nhánh `views: tight` **chỉ nhìn crop khuôn mặt**, nơi
không có nền. Một cảnh ngược sáng thật làm **mặt tối đi** còn nền cháy trắng; ở đây nó đang bôi
trắng lên chính khuôn mặt. Số đo khớp với chẩn đoán: bão hoà rơi 51,3% → **9,0%**, độ sáng
53,3% → **16,3%**. **Tắt.** Con số −0,724 giữa nền cháy sáng và điểm vẫn đúng — nó đo trên
**khung đầy đủ**, và nếu muốn khai thác thì phải cho model nhìn thấy nền, không phải bôi trắng
lên mặt.

**Phơi sáng và tương phản thì giữ, dù cũng âm.** Đổi lấy độ phủ ở đây là mở lại một lỗi đã đo:
làm tối 15% kéo một khuôn mặt thật từ 0,9999 xuống **0,026**, và `measurements/antispoof` §39 đã đo rằng thu hẹp dải làm
AUC rơi ở **cả ba miền**. `vignette` thì tối bốn góc và nhân đúng 1,0 ở giữa khung — nơi khuôn
mặt nằm — nên nó không thay được `backlight`, mà cũng không cần thay.

#### Đích giám sát 6×6 ô: đã chạy, đã đo, **bị bác**

Mọi mục trên đây đổi **thứ model được ăn**. Mục này đổi **câu hỏi bắt nó trả lời**, và đó là
trục duy nhất chưa đụng tới sau khi 12 hướng phía dữ liệu đã bị số đo đóng lại
(`docs/thesis/nghien-cuu-chong-gia-mao-ov5640.md`).

Cross-entropy nhị phân hỏi model đúng **một** câu cho cả khung hình. Một câu duy nhất thì
trả lời được bằng **bố cục tổng thể** — chân dung chính diện, nền sạch, sáng đều — và đó
đúng là thứ model đang làm: ảnh thẻ hiển thị trên màn hình ăn **0,999**, trong khi mặt thật
thiếu sáng rớt xuống 0,135. Nó phân loại *phong cách ảnh*, không phân loại *bề mặt sống*.

**Bản đồ không gian vẫn còn nguyên, chỉ đang bị vứt đi.** Chuỗi hạ mẫu 81 → 41 → 21 → 11 → 6
để lại `head` xuất ra **6×6 × 256**, rồi `head_dw` — depthwise kernel 6×6 — bóp nó về một
điểm. Gắn thêm **một conv 1×1, 256 → 1** vào chính bản đồ ấy là có **36 quyết định độc lập**,
mỗi ô phủ ~13×13 điểm ảnh đầu vào. Không còn bố cục toàn cục nào để bám: từng mảnh bề mặt
phải tự đứng vững.

Hàm mục tiêu thành `L = CE(nhãn) + λ · BCE(bản đồ 6×6)`, nhãn bản đồ là hằng số theo lớp vì
crop **đã là** khuôn mặt — giá trị nằm ở chỗ ép tính cục bộ, không ở chỗ khoanh vùng.
Đây là dạng rẻ nhất của pixel-wise supervision; bản đồ độ sâu giả cần một bộ khớp 3DMM chạy
trên cả pool, còn bản đồ nhị phân thì không cần gì.

| | |
|---|---|
| Tham số thêm khi train | **257** |
| Tham số thêm trên board | **0** — đầu phụ bỏ lúc xuất, `head_dw` trở đi không đổi một byte |
| Arena, latency, 81×81 | không đổi |


**Nghiệm thu, chốt trước khi train** — 21 khung tấn công + 64 khung mặt thật của OV5640, giữ
hoàn toàn ngoài tập huấn luyện. Đạt khi **ACER dưới 0,1425** *và* số khung mặt thật bị chặn
**không vượt 2/64**. Thiếu một trong hai là trượt.

**Kết quả 14/09, 90 epoch, cùng pool với bản không có đầu phụ:**

| Model | AUC | ACER | Giả lọt ≤5% | Thật bị chặn |
|---|---|---|---|---|
| chroma 13/09 | **0,8668** | **0,1425** | 23,8% | **2/64** |
| cùng pool, không đầu phụ | 0,8512 | 0,1964 | 66,7% | 15/64 |
| **có đầu phụ 6×6** | 0,7552 | 0,2675 | 52,4% | 14/64 |

**Trượt cả hai vế**, và kém hơn chính bản đối chứng cùng pool: AUC −0,096, ACER +0,071. Chỉ
nhỉnh hơn ở tỉ lệ giả lọt. Đầu phụ vì thế **bị bác**, và repo không giữ
mã của nó.

**Nhưng phép đo này lại trả về thứ giá trị hơn kết quả của nó.** Chấm lại chính run ấy ở giữa
lịch train:

| | epoch 45 | epoch 90 |
|---|---|---|
| val EER — thước đo gián tiếp | 0,1934 | **0,1624** ↓ tốt lên |
| AUC trên OV5640 | **0,8616** | 0,7552 ↓ tệ đi |

**Trong cùng một lần train**, proxy đi lên đều trong khi thiết bị đi xuống. Hiện tượng "proxy
tăng thì thiết bị giảm" trước đó chỉ thấy khi so **giữa hai run**; đây là lần đầu nó lộ ra
**bên trong một run**, tức nó không phải hệ quả của việc đổi pool hay đổi siêu tham số. Càng
train lâu, model càng khớp phân bố pool và càng lệch khỏi camera thật.

Hệ quả cho mọi arm về sau: **vấn đề không nằm ở kiến trúc hay hàm mục tiêu.** Pool và camera là
hai phân bố khác nhau, và không một đích giám sát nào sửa được điều đó từ phía pool. Trước khi
đề xuất arm tiếp theo, đọc `docs/thesis/nghien-cuu-chong-gia-mao-ov5640.md` — mười ba hướng đã
đóng bằng số đo, và cái duy nhất còn mở đều cần khung ảnh tấn công thật từ chính OV5640.

#### Đích giám sát bản đồ độ sâu 21×21

Mục 6×6 phía trên bị bác, và lý do hỏng nằm ở **nhãn**, không ở ý tưởng. Nhãn bản đồ nhị phân
là **hằng số theo lớp**: mọi ô của mặt thật gán 1, mọi ô của ảnh giả gán 0. Nó lặp lại đúng
cái nhãn 36 lần mà không thêm một bit thông tin nào, nên model vẫn trả lời được bằng phong
cách ảnh — chỉ là phải trả lời 36 lần.

Bản đồ độ sâu đổi hẳn câu hỏi: mặt thật mang **hình khối 3D riêng của từng ảnh** (sống mũi
nhô, hốc mắt lõm, má lùi, đổi theo tư thế), ảnh giả là **mặt phẳng**. Model phải dựng lại
hình học từ một ảnh đơn.

**Đây là lý do nó đáng thử sau khi mọi hướng phía dữ liệu đã đóng:** hình khối 3D là **vật
lý**, không phải phong cách ảnh. Một khuôn mặt là 3D dù chụp bằng máy web của CelebA hay bằng
OV5640; một tấm kính là phẳng trong cả hai. Toàn bộ chẩn đoán ở
`docs/thesis/nghien-cuu-chong-gia-mao-ov5640.md` §14–15 là *model học phong cách, mà phong
cách pool ngược dấu với board* — đây là trục đầu tiên miễn nhiễm với chẩn đoán đó.

**Gắn ở tầng 21×21**, tức bản đồ sau `down_2`, chứ không ở 6×6: tài liệu FAS dùng 32×32, và
ở 6×6 thì hình khối của mọi khuôn mặt bóp lại gần như giống nhau — *giữa gần, rìa xa* — nên
nhãn lại thoái hoá về hằng số, đúng cái đã hỏng.

Hàm mục tiêu: `L = CE(nhãn) + λ · MSE(bản đồ 21×21)`.

Nhãn sinh **ngoại tuyến** bằng một bộ ước lượng độ sâu ONNX chạy trên crop của pool, phía
tấn công gán **toàn 0** theo quy ước. Chạy bằng `onnxruntime` đã khai trong `pyproject.toml`,
không thêm gói nào.

| | |
|---|---|
| Tham số thêm khi train | **conv 1×1, C → 1** ở tầng 21×21 |
| Tham số thêm trên board | **0** — đầu phụ bỏ lúc xuất |
| Arena, latency, 81×81 | không đổi |
| Cần dữ liệu thiết bị mới | không |

**Điều kiện đúng đắn của nhãn, và là rủi ro lớn nhất của mục này:** bản đồ độ sâu phải chịu
**đúng** mọi phép biến đổi hình học mà crop chịu — `roll`, `translate`, `crop_scale`,
`horizontal_flip`. Sai một phép thì nhãn lệch khỏi ảnh **trong im lặng**, không test nào bắt
được và số đo sẽ tệ mà không rõ vì sao. Chỉ `roll` đi qua cơ chế `views()`; ba phép còn lại
gọi thẳng tên trường nên phải sửa tay từng phép.

**Lỗ hổng không được đóng, phải ghi rõ:** nhãn phía tấn công vẫn là hằng số, nên model **vẫn
có thể** lách bằng phong cách — thấy phong cách pool-live thì xuất hình mặt, thấy phong cách
pool-spoof thì xuất 0. Thứ ngăn nó là phía mặt thật: 441 ô phải khớp một hình khối **cụ thể,
đổi theo từng ảnh**, không đoán bừa được. Đó là ép gián tiếp, không phải khoá chặt.

**Kết quả: làm tệ đi, không dùng** (`nghien-cuu-chong-gia-mao-ov5640.md` §16.6). Hai run cùng 36 shard CelebA, cùng
5 epoch, cùng seed, chỉ khác `depth_weight`: ở epoch 3 bản có độ sâu loại oan 10 mặt thật,
đối chứng loại 6, và đối chứng thắng trên mọi thước. Đầu phụ có học — mất mát của nó tụt từ
0,3334, đúng nghiệm "đoán phẳng hết", xuống 0,2438 rồi chững — nhưng thân model không dùng tới.
Vì thế repo không giữ bộ sinh nhãn độ sâu.

#### SSDG — ép mặt thật giống nhau giữa các miền: đã chạy, đã đo, **bị bác**

Ba mảnh, tất cả chỉ sống lúc train và **biến mất khi xuất**: eval trả về đúng một tensor logit
như cũ, nên đồ thị INT8, arena và 81×81 không đổi một byte. Giá lúc train là **1.161 tham số**
(128 × 9 + 9).

1. **Đối kháng một phía.** Một đầu tuyến tính đoán *khung hình này từ nguồn nào*, nhưng chỉ
   được nuôi bằng **mẫu mặt thật**, và nối vào thân qua một lớp **đảo dấu gradient**. Thân vì
   thế học cách làm đầu ấy đoán sai — tức đặc trưng của mặt thật thôi mang dấu vết của camera
   đã chụp. Phía tấn công **không** bị ép như vậy: mỗi kiểu tấn công được phép khác nhau.
2. **Triplet bất đối xứng.** Gom nhãn lại: mọi mặt thật là **một lớp**, còn tấn công của mỗi
   miền là **lớp riêng**. Triplet trên nhãn ấy kéo mặt thật của mọi nguồn lại gần nhau, đẩy
   các kiểu tấn công ra xa nhau, và vẫn tách thật khỏi giả.
3. Đặc trưng chuẩn hoá về độ dài đơn vị trước khi tính khoảng cách.

**Nó chỉ chạy được nếu một batch mang nhiều miền.** Một thư mục shard là một miền, nên worker
đọc **hết shard này mới sang shard khác** thì batch chỉ mang **1–2 miền** (đo 14/09): đầu đối
kháng không có gì để phân biệt và triplet không có cặp khác miền nào. Bộ đệm xáo 2.048 mẫu
không cứu được vì nó chỉ trộn quanh một ranh giới shard.

Nên loader của nhánh đọc **xen kẽ 12 shard cùng lúc**, và chọn shard mở tiếp **theo miền chưa có
mặt** chứ không theo thứ tự — vì `unique_live`/`unique_replay` lặp năm lần trong split nên chọn
theo thứ tự sẽ để chúng chiếm trọn cửa sổ. Đo được **2–6 miền mỗi batch**, không batch nào một
miền. Loader ấy vẫn là loader của nhánh (`tasks/antispoof/data.py`).

**Kết quả: trượt nặng.** Run 90 epoch chỉ đổi một biến là SSDG ra AUC 0,5938, ACER 0,2615
(`nghien-cuu-chong-gia-mao-ov5640.md` §12.2), thấp hơn chính pool ấy khi không có nó 0,257 AUC.
Lý do nằm sẵn trong số đo: độ lệch nằm giữa **pool và camera**, mà SSDG chỉ san phẳng chênh
lệch **giữa các miền có trong pool** — OV5640 không phải một trong số đó — và phía mặt thật chỉ
có **4 trong 9** thư mục, nên đầu đối kháng thường chỉ thấy 2 miền mỗi batch. Repo không giữ mã
SSDG.

#### Model sống bằng dải mắt–mũi, nên che chỗ đó là hỏng — và đó là ràng buộc hai chiều

Đo trên 44 khung mặt thật đang được chấm 0,9995, phá dần từng kiểu rồi chấm lại:

| Kiểu phá | 15% | 30% | 45% | 60% |
|---|---|---|---|---|
| Che phần **dưới** mặt (mồm, cằm) | 0,999 | 0,998 | 0,998 | **0,951** |
| Che **dải giữa** (mắt, mũi) | 0,997 | 0,743 | **0,076** | 0,295 |
| Che một **cạnh** | 0,998 | 0,981 | 0,726 | 0,510 |
| Mép khung cắt **ngang** | 0,959 | 0,870 | 0,749 | **0,077** |
| Mép khung cắt **trên** | 1,000 | 0,997 | 0,999 | 0,990 |

Che mồm gần như vô hại; che mắt là chết. Cắt mép trên vô hại; cắt mép ngang là chết. Suy ra
**khẩu trang chạy được**, còn bàn tay đưa lên quá sống mũi thì không.

Đây không thuần tuý là lỗi. Dải mắt–mũi là nơi tập trung tín hiệu sống — độ nổi sống mũi,
hốc mắt — nên model bám vào đó là **đúng thiết kế**. Dạy nó bỏ qua vùng ấy là dạy nó chấp
nhận cả những đòn tấn công cũng thiếu vùng ấy. Vì thế hai biện pháp dưới đây phải đi cùng
nhau, và biện pháp chặn đứng trước.

**Chốt 1 — tiền kiểm hình học, chạy trước khi chấm.** Hộp mặt phải nằm trọn trong **vùng
ảnh thật** của khung, có lề. Không đạt thì trả về "đưa mặt vào khung", **không** trả về
phán quyết sống/giả. Vùng ảnh thật là khung đã trừ viền letterbox: đường thu ảnh có thể độn
đen hai bên, và `fitted_box` không biết phân biệt đen với tường nên sẽ kéo viền vào crop.

**Chốt 2 — augment che, có cổng, rút cùng phân bố cho cả hai lớp.** Một khối chữ nhật xám
đặt ngẫu nhiên trong hộp mặt. Cổng
xác suất là bắt buộc, cùng lý do đã ghi ở mục tỉ lệ crop: phép này một chiều, không cổng
thì mọi mẫu đều bị che và tập train rời khỏi điều kiện vận hành. Rút cùng phân bố cho cả
hai lớp là bắt buộc, nếu không thì "bị che" trở thành đường tắt dự đoán nhãn.

Nghiệm thu phép augment này bằng **APCER**, không chỉ BPCER. Nó nới điều kiện chấp nhận nên
rủi ro cố hữu là cho tấn công lọt; một bản vá kéo BPCER xuống mà đẩy APCER lên là bản vá
hỏng.

#### Tổng liều augment phải đo, không cộng dồn

Mỗi phép augment ở trên có một khoảng cách đo được mà nó nhắm vào, và số đo cho từng phép
đứng riêng. Nhưng chúng **chồng lên nhau** trong cùng một mẫu, và tổng liều đó chưa từng đo.
Với các cổng hiện tại (`measurements/antispoof` §23): xác suất một mẫu tới model **nguyên
vẹn** là **5,2%**, trung bình mỗi mẫu chịu **2,25 phép**, và **40,3%** số mẫu chịu từ ba phép
trở lên. "Nén lại q30 + nghiêng 15° + che 40% mặt" trên cùng một crop có còn giống ảnh kiosk
hay không, chưa bảng nào trả lời.

Bốn luật:

1. **Không thêm phép nào chưa có khoảng cách đo được** giữa tập train và khung kiosk mà nó
   nhắm vào. Phép nhắm vào một đường tắt *của dataset* (như hoán nền, đã bỏ) là dấu hiệu dữ
   liệu hoặc kiến trúc sai chỗ — sửa ở đó, không sửa bằng augment.
2. **Đổi bất kỳ cổng nào thì ghi lại bộ ba** (P nguyên vẹn, kỳ vọng số phép, P ≥ 3) vào
   `measurements/antispoof`, tính từ `config.resolved.yaml` của run.
3. **Đối chứng tổng liều trước khi thêm**: một arm chỉ giữ nhóm mô phỏng đường ảnh OV5640,
   một arm đủ phép, cùng seed cùng lịch (§4.2), so trên bộ khung camera. Arm ít phép không
   kém thì phần dư là gánh nặng, cắt.
4. Dữ liệu kiểm chứng phải rộng hơn 5 clip trước khi đọc bảng đối chứng đó: mỗi điều kiện
   chụp là **một** điểm dữ liệu, không phải 12.

#### Recog trên ESP-DL: trọng số nhập từ FRBench MobileFaceNet-ECA

`model/mobilefacenet_eca.py` dựng lại kiến trúc MobileFaceNet-ECA mà FRBench phát hành trong
`weights-v1.0.0` (`mobilefacenet_arcface_ms1m.pth`, sha256 bắt đầu `0a6c62d8ae6ce2d4`): 112×112,
đầu `GDC`, embedding 512, PReLU, 15 khối ECA. Tên thuộc tính giữ **đúng như kho gốc** để
`load_state_dict(strict=True)` nạp thẳng, không bảng đổi tên nào. Trọng số này **không train trên
dữ liệu của dự án**; giá trị của nó nằm đúng ở đó — cùng cỡ mạng, nhưng train đủ lịch trên MS1M.

**ECA nhân broadcast, không `expand_as`.** Khối ECA gốc tính trọng số kênh `[N,C,1,1]` rồi
`expand_as` lên `[N,C,H,W]` trước khi nhân, và ONNX ghi bước ấy thành op `Expand`. ESP-DL 3.3.11
không có module `Expand`: nạp bản trial lên board ngày 23/09 thì `dl::Model` dừng giữa chừng,
tensor `embedding` không tồn tại, `test()` FAIL và app đọc con trỏ rỗng. `Mul` đã tự broadcast
`[N,C,1,1]` × `[N,C,H,W]`, nên bỏ `expand_as` ra đúng cùng hàm — đo trên host lệch **0,0**.
Đây là chỗ duy nhất port khác kho gốc, và nó chỉ đổi đồ thị ONNX, không đổi trọng số.

**Đường TFLite xuất ECA trên `[N,1,C,1]`.** Bản `squeeze(-1) → transpose → Conv1d` không qua được
onnx2tf: đổi NCHW sang NHWC xong, nó đặt `Squeeze` sau `GlobalAveragePool` lên trục kênh thay vì
trục W, và xuất run `2106` dừng ở `wa/conv_23/eca/Squeeze` ("expected a dimension of 1, got 64").
Khi `export_spec` được gọi với `runtime="tflite"` (`to_onnx`, `ptq_tflite`), `ECAModule` dàn
`[N,C,1,1]` thành `[N,1,C,1]` bằng `Reshape`, chập bằng chính trọng số `Conv1d` dựng thành
`[1,1,k,1]` với đệm `(k//2, 0)`, rồi dàn về: cùng trọng số, cùng phép cộng, test host khớp dưới
1e-5. Đồ thị ESP-DL giữ dạng `squeeze/transpose` vì `ChannelConv` và `MulAdd` (§3.7) bắt đúng mẫu ấy.

**Nhập bằng `import_frbench.py`, theo đúng khuôn `import_minifasnet.py`.** Script viết run đúng
cấu trúc §4.2 — `config.resolved.yaml`, `split.lock`, `env.txt`, `ckpt/{best,last}.pth` ở định
dạng checkpoint của `Trainer` — với tag `imported` và `run.notes` mang tên file cùng sha256 của
trọng số gốc, nên `30_quantize.sh`, `update_lock.py` và `22_train_recog.sh train.resume=` chạy như
với mọi run. `--onnx` kiểm parity với một ONNX xuất từ code của chính FRBench trước khi ghi run.
Fine-tune về sau là một run con, ghi `resumed_from` về run nhập.

**Số trên host, INT8 là mô phỏng ESP-PPQ của đúng đồ thị lên chip.** Bản không `Expand` xuất từ run
nhập `recognition/20260923-2106_59828c4_9a6954` chấm lại bằng `host_bench.py --runtime espdl` ra
**đúng từng số** của bản trial còn `Expand`, và FP32 của run khớp bản trial trong 0,001:

| | LFW (acc / TAR@1e-3 / @1e-4) | CFP-FP | AgeDB-30 |
|---|---|---|---|
| FP32 FRBench MBF-ECA | 0,9963 / 0,995 / 0,993 | 0,9521 / 0,830 / 0,814 | 0,9680 / 0,895 / 0,779 |
| **ESP-DL FRBench MBF-ECA** | **0,9958 / 0,994 / 0,985** | 0,9440 / **0,756** / 0,669 | **0,9565 / 0,841 / 0,768** |
| ESP-DL w64 PReLU tự train `0932` | 0,9940 / 0,987 / 0,978 | 0,9514 / 0,707 / 0,683 | 0,9358 / 0,599 / 0,344 |
| ESP-DL w32 ReLU `1750` | 0,9892 / 0,968 / 0,835 | 0,9140 / 0,566 / 0,487 | 0,9098 / 0,424 / 0,190 |
| TFLite INT8 w32 `1750` (đối chứng TFLM) | 0,9783 / 0,888 / 0,817 | 0,8740 / 0,361 / 0,238 | 0,8835 / 0,307 / 0,228 |

CFP-FP là chỗ bản nhập mất nhiều nhất khi lượng tử hoá (TAR@1e-4 0,814 → 0,669). Nghi 15 khối
ECA, tức sigmoid rồi nhân, chịu kém lượng tử hoá per-tensor 🔬; chưa thử giữ riêng chúng ở w8a16.

### Lớp 3 — Nén cấu trúc

| Kỹ thuật | Ghi chú |
|---|---|
| **Structured pruning** (channel/filter, tiêu chí BN-γ hoặc L1-norm) | **Chỉ dùng loại này.** Unstructured/sparse pruning **vô nghĩa trên MCU** — không có kernel sparse |
| Iterative prune → fine-tune | Cắt ≤ 20% kênh mỗi vòng, fine-tune lại, lặp |
| Khi nào bỏ qua | Cả 3 model đã rất nhỏ; nếu đo thấy accuracy tụt > 1% khi cắt 10% kênh thì **bỏ hẳn bước này** |
| Layer fusion (Conv+BN+ReLU) | **Bắt buộc** trước khi quantize — TFLite Converter và ESP-PPQ làm tự động với Conv+BN, phải mở visualizer xác nhận. **`Linear` + `BatchNorm1d`** thì ESP-PPQ không gộp và dừng ở BN trên tensor 2 chiều, nên `compress/quant/fold_bn.py` gập nó vào `Linear` ở tầng torch trước khi xuất ONNX |

### Lớp 4 — Lượng tử hoá

**Mức chi tiết (granularity)**

Hai runtime lượng tử hoá theo hai luật khác nhau, và luật là của runtime chứ không phải lựa
chọn của dự án:

| Mức | TFLM + esp-nn (đối chứng) | ESP-DL trên ESP32-S3 (deploy) |
|---|---|---|
| Weight | ✅ **Per-channel bắt buộc**, TFLite hỗ trợ sẵn — cả 3 model đầy depthwise conv, range giữa các kênh lệch rất lớn | **Per-tensor**, scale là **luỹ thừa 2** — kernel S3 của ESP-DL chỉ nhận một exponent mỗi tensor |
| Activation | Per-tensor, **bất đối xứng** (có zero point) | Per-tensor, **đối xứng**, luỹ thừa 2, zero point 0 |
| Bù cho per-tensor | — | **Layerwise equalization bắt buộc** (Kỹ thuật bổ trợ, dưới) |
| INT16 activation × INT8 weight | ❌ Không dùng — kernel INT16 của ESP-NN hạn chế, mất phần lớn tăng tốc | Bậc 3 của thang (§3.7): các lớp nhạy nhất lên 16 bit, cả trọng số lẫn activation, khi bậc 2 trượt cửa |

Zero point bất đối xứng của TFLite là thứ ép esp-nn nhân ở 16 bit (`ee.vmulas.s16`); ESP-DL nhân
thẳng 8 bit (`EE.VSMULAS.S8`). Đó là một phần lớn của mức nhanh 5,6× đo ở trial 23/09.

**Kỹ thuật bổ trợ**

| Kỹ thuật | Vì sao cần |
|---|---|
| **Cross-Layer Equalization (CLE)** | Cân bằng range **weight** giữa các layer liền kề bằng phép scale tương đương, làm trước PTQ, không cần train lại. **TFLM: không mặc định bật, phải đo từng nhánh.** Nó chỉ cân weight, trong khi TFLite lượng tử hoá **activation theo per-tensor**; trên MiniFASNetV2-SE phép cân ấy đẩy dải activation của lớp `expand` lên 3,1× và kéo lớp `project` xuống 0,28×, làm nhánh residual bị làm tròn mất và EER tăng **53%** dù hàm FP32 không đổi (`measurements/antispoof` §32). **ESP-DL: bật ở cả ba nhánh**, bằng layerwise equalization của ESP-PPQ (4 vòng, ngưỡng 0,4, `opt_level` 2) — weight ở đây cũng per-tensor, nên không cân thì kênh nhỏ bị làm tròn về 0: anti-spoof trên 87 khung chỉ giữ **40/62** mặt thật khi tắt (trial 23/09) |
| **Bias correction / bias absorption** | Bù sai số trung bình do quantize gây ra ở bias — miễn phí, luôn nên làm |
| **Chọn thuật toán calibration** | `min-max` (nhạy outlier) vs **`percentile 99.9%`** vs `MSE` vs `KL/entropy` — thử cả 4, chọn theo accuracy. 300–500 ảnh calib là đủ |

### Lớp 5 — Runtime ESP32-S3

**Hai runtime, chọn lúc biên dịch bằng `AI_RUNTIME` (§4.5.6).** ESP-DL là runtime deploy;
TFLite Micro **ở lại nguyên vẹn và build được**, vì nó là một nửa của bảng đối chứng trong báo
cáo. Mỗi ảnh firmware chỉ link một runtime, nên flash chỉ trả giá cho cái đang chạy.

**Bảng đối chứng chạy đúng ba model đang deploy, không model nào khác.** Ba run trên
`contracts/models.lock.json` — detect `1616`, spoof `0118_5d7b35`, recog `2106` — giữ nguyên kiến
trúc và trọng số FP32, đo trên ba cấu hình:

| Cấu hình | File model | Build |
|---|---|---|
| ESP-DL | đúng ba file `.espdl` trên lock | `make fw-bench-ai RUNTIME=espdl` |
| TFLM + esp-nn | `.tflite` Q1 của chính ba run ấy: PTQ per-channel, gập BN, sửa bias, calib 300 ảnh val (chặng TFLite của `make quantize`) | `RUNTIME=tflm` (`NN_OPTIMIZED`) |
| TFLM không esp-nn | cùng ba file `.tflite` | `RUNTIME=tflm_ansi` (`NN_ANSI_C`: bảy op có kernel esp-nn chạy bản C của nó; PAD, RESIZE, MEAN, LOGISTIC, PRELU là bản tham chiếu của TFLM ở cả hai cấu hình) |

ESP-DL deploy recog bằng QAT và spoof có một lớp int16 (§3.7), hai thứ chỉ ESP-PPQ làm được; bảng
ghi kèm hàng PTQ của ESP-DL trong thang để có một cặp cùng cách lượng tử.

- **Trên board** (`test_apps/bench_ai`), bố trí lõi như kiosk: model chạy ở main task trên lõi 1
  như `ai_task`, task tải PSRAM của preview (một khung 480×320 RGB565 mỗi 70 ms) ở lõi 0 như
  `cam_task`. Cùng lõi thì model đứng chờ mỗi lượt chép khung, khác lõi thì hai lõi chia bus PSRAM;
  kiosk là trường hợp sau, dù hai cách ra cùng mức chậm (`latency.md` §16). Đo: latency từng model
  (median, p95, rảnh và có tải), một lượt detect → spoof → recog, thời gian dựng, RAM nội và PSRAM
  lấy khi dựng (cả ba và từng model), RAM còn trống và khối PSRAM liền lớn nhất, arena TFLM đã dùng,
  đỉnh stack của một lượt ba model (task thăm dò riêng, không tính Unity), heap qua 50 lượt, giá chép
  trọng số từ flash sang PSRAM, CRC đầu ra. Hai cấu hình TFLM phải ra cùng CRC: esp-nn khớp bản C của
  nó từng bit (`NN_SKIP_NUDGE` tắt).
- **Tài nguyên tĩnh và môi trường**, chụp từ đúng bản build vừa nạp (`make fw-bench-ai-run`): cỡ ảnh
  app, flash code và rodata, IRAM, DRAM `.data` + `.bss`, mọi thư viện có cỡ khác nhau giữa các bản
  build kể cả thứ runtime kéo theo (`idf.py size`, `size-components`); sdkconfig, phiên bản ESP-IDF,
  GCC và component (`dependencies.lock`); chip, xung CPU, flash, PSRAM đọc từ log khởi động. Độ phức
  tạp từng model — tham số và MAC của conv, depthwise, FC — đếm trên file `.tflite`, quy ra MAC mỗi
  chu kỳ CPU ở từng cấu hình.
- **Độ chính xác chấm trên máy**, cùng thước với thang lượng tử (`ml/bench/host_bench.py`). ESP-DL
  qua mô phỏng ESP-PPQ, mà `model->test()` giữ khớp chip từng bit; TFLite qua kernel tham chiếu
  (`BUILTIN_REF`). Board chạy đúng kernel tham chiếu của TFLM; `BUILTIN_REF` trùng TFLM từng tensor
  ở detect và spoof, còn ở recog lệch FC cuối vài đầu ra một bậc (`latency.md` §17). `bench_ai` in
  điểm live và cả embedding trên đầu vào tổng hợp của nó, nên mục So khớp đo được board lệch máy bao
  nhiêu; kernel mặc định của TFLite làm tròn khác hẳn nên không dùng để chấm. Detect: AP từng mức và
  AP ≥ 38 px.
  Spoof: AUC, APCER, BPCER và EER trên CelebA-Spoof, cùng 87 khung OV5640. Recog: accuracy,
  TAR@1e-3, TAR@1e-4 và EER trên LFW, CFP-FP, AgeDB-30. Hàng ESP-DL phải ra lại đúng số đã ghi
  ở `docs/measurements/<nhánh>/quant_ladder.md`.
- **Báo cáo** `docs/measurements/runtime_compare.md` do `make runtime-report` sinh từ log của board,
  ảnh chụp build và kết quả chấm, không sửa tay: tóm tắt, môi trường đo, model, thời gian, tốc độ
  quy đổi (khung/giây, MAC mỗi chu kỳ, hệ số tăng tốc), tài nguyên (flash, RAM tĩnh, RAM động,
  stack), độ chính xác, so khớp. Ghi ảnh model TFLM lên board thì `make board-save STORAGE=1`
  trước, `board-restore` sau.

Bộ đối chứng trước E9-T51 (`1616` / `1050` / `1750`), đo 23/09: một lượt 1.271 ms với TFLM, 228 ms với ESP-DL
cùng model (`latency.md` §13).

| Kỹ thuật | TFLM + esp-nn (đối chứng) | ESP-DL (deploy) |
|---|---|---|
| **Tensor ở đâu** | Arena; person_detection của ESP-NN: **2300 ms → 54 ms** khi bật ESP-NN + arena ở RAM nội. Dự án đặt cả hai arena ở PSRAM vì RAM nội không đủ chỗ (§3.8) | Mỗi `dl::Model` tự lập kế hoạch bộ nhớ (`MEMORY_MANAGER_GREEDY`), `max_internal_size = 0` nên mọi tensor ở PSRAM |
| **Align 16 byte** | `heap_caps_aligned_alloc(16, …)` — SIMD của LX7 yêu cầu | ESP-DL tự căn; payload trong ảnh `models_0` căn 16 B, nếu không nó buộc chép |
| **Quy tắc bộ nhớ** | Xem §3.8 — **Σ tail + max(head)** khi các interpreter dùng chung một `MicroAllocator` | Không có arena chung: mỗi model sở hữu bộ nhớ của mình, cộng dồn. Object nhỏ của model (module, tên tensor) dựng trong guard `heap_caps_malloc_extmem_enable(0)` để nằm ở PSRAM, trả RAM nội cho DMA và Wi-Fi (§6.4) |
| **Trọng số** | Đọc thẳng từ flash mmap, **0 byte RAM**. Bản chép PSRAM cho TFLM là E9-T28, chưa có | Nhận con trỏ vào chính mmap ấy (`MODEL_LOCATION_IN_FLASH_RODATA`) rồi **chép sang PSRAM** lúc nạp (`param_copy`), từng nhánh bật/tắt bằng `AI_WEIGHTS_PSRAM_*`, mặc định bật: đo 23/09 chép nhanh hơn ở cả năm model thử, 3% ở detect tới 25% ở recog w64 |
| **Chọn op** | **`MicroMutableOpResolver` riêng từng model** — chỉ đăng ký đúng op cần, giảm vài chục KB flash so với `AllOpsResolver` | Thư viện đăng ký sẵn mọi module, **858 KB flash** khi link; không có cách tỉa mà không sửa code Espressif (CLAUDE.md §6 cấm). Đó là lý do slot OTA lên 2,75 MB (§6.1) |
| **Kiểm model trên chip** | Parity hậu xử lý qua `contracts/golden/` | Thêm bản dò (§3.7): `model->test()` trên đồ thị và các bản cắt, mẫu thử là một khung OV5640 thật, rồi đồ thị trên nhiều khung thật. Chip phải khớp mô phỏng **từng bit** ở tensor int8 — `Model::test()` so int8 với sai số 5e-5 — và lệch tối đa một bước ở tensor int16. `components/ai_engine/test_apps/probe` chạy nó; `test_apps/bench_ai` vẫn chạy `model->test()` cho mọi entry của ảnh sản phẩm |

Bốn kỹ thuật chung cho cả hai runtime:

| Kỹ thuật | Cách làm |
|---|---|
| Cấu hình sdkconfig | `CONFIG_ESP32S3_INSTRUCTION_CACHE_32KB` · `CONFIG_ESP32S3_DATA_CACHE_64KB` · `CONFIG_SPIRAM_SPEED_80M` · `CONFIG_SPIRAM_MODE_OCT` · `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240` · `CONFIG_COMPILER_OPTIMIZATION_PERF` |
| Hot path vào IRAM | Hàm hậu xử lý (NMS, affine warp) đặt `IRAM_ATTR` nếu profiler chỉ ra nghẽn |
| Chạy tuần tự + early exit | Không dấu hiệu nào của người trong **một phút** → **model, camera và màn nghỉ cùng lúc**. Hai mức nghỉ và danh sách nguồn đánh thức ở **§5.4**. Detect không thấy mặt → **dừng**, không chạy spoof/recog. Spoof fail → không chạy recog. Tiết kiệm ~70% năng lượng |
| Cache embedding | Chỉ chạy recog khi spoof pass **và** box ổn định qua 2 frame liên tiếp |

### Lớp 6 — Đo lường (làm song song, không để cuối)

| Chỉ số | Cách đo |
|---|---|
| Arena thật từng model | TFLM: `interpreter->arena_used_bytes()` ngay sau `AllocateTensors()`. ESP-DL: `dl::Model::profile_memory()` sau khi dựng, cộng hiệu `heap_caps_get_free_size` trước/sau |
| Latency từng model | `esp_timer_get_time()` bọc quanh `Invoke()` / `run()` |
| Latency từng **op** | TFLM: `tflite::MicroProfiler` — chỉ ra op nào không có kernel ESP-NN. ESP-DL: `dl::Model::profile_module()`. Cả hai chỉ bật khi `AI_PROFILING` |
| RAM đỉnh toàn hệ | `heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)` + `MALLOC_CAP_SPIRAM` |
| Watermark stack từng task | `uxTaskGetStackHighWaterMark()` — chỉnh lại stack cho khít |
| Accuracy trên thiết bị | Firmware chế độ `bench`: đọc ảnh từ LittleFS → chạy pipeline → kéo khung OV5640 về bằng `ml/bench/device_client.py`, chấm trên host bằng mô phỏng ESP-PPQ của đúng file INT8 (bản dò giữ khớp chip từng bit, §3.7) |
| Nhiệt độ + dòng | Đo dòng thật lúc Wi-Fi TX + AI + loa cùng lúc |

### 3.7 Thang lượng tử hoá và quy trình đưa model lên chip

**TFLM dừng ở Q1, ESP-DL leo thang bốn bậc.** TFLM là runtime đối chứng nên chỉ có hai mốc: Q0
FP32, trần để so; Q1 PTQ per-channel + fold BN + bias correction, CLE chỉ bật khi đo được là có lợi
trên chính nhánh đó (Lớp 4). ESP-DL là runtime deploy: kernel S3 nhận **một số mũ luỹ thừa 2 cho cả
tensor**, đối xứng, zero point 0, ở cả trọng số lẫn activation, nên một nhánh có dải kênh lệch nhau
mất độ chính xác đúng ở luật ấy. Mỗi nhánh ESP-DL đi **trọn** thang dưới đây — bậc nào cũng dựng và
chấm, kể cả khi bậc trước đã đạt cửa — rồi chọn **một** hàng theo luật chọn ở dưới bảng cửa. Bậc 3, bậc 4 và
các hàng biến thể dựng trên **hàng nền**: trong các hàng của những bậc trước, hàng đạt cửa có thước chính cao nhất;
chỉ khi chưa hàng nào đạt cửa mới lấy hàng thước cao nhất. Một hàng trượt cửa mà làm nền thì các hàng dựng trên nó,
nhất là hàng biến thể nhanh hơn, dễ trượt theo.

| Bậc | Làm gì | Code | Khi nào |
|---|---|---|---|
| 1 | PTQ ESP-PPQ `esp32s3` w8a8, gập BN (cả `Linear` + `BatchNorm1d`), **layerwise equalization** (4 vòng, ngưỡng 0,4, `opt_level` 2), bias correction | `ptq_espdl.py` | luôn |
| 2 | Bốn thuật toán hiệu chuẩn — min-max, percentile, MSE, KL — trên cùng tập hiệu chuẩn | `ptq_espdl.py` | luôn, bảng bốn cột |
| 3 | int16 cho các lớp nhạy nhất, xếp theo SNR từng lớp của ESP-PPQ trên đồ thị của hàng nền bậc 2 (dưới bảng); mỗi dòng `int16_top{k}` cho k lớp đứng đầu, cả trọng số lẫn activation của lớp ấy ở 16 bit | `mixed_espdl.py` | luôn |
| 4 | QAT: học tiếp tham số float của chính đồ thị int8 qua lượng tử giả của ESP-PPQ, gradient đi thẳng qua phép làm tròn, số mũ giữ như lúc hiệu chuẩn, nên đồ thị học xong là đồ thị xuất ra chip | `qat_espdl.py` | luôn, sau cùng: đây là một lượt train trên GPU, mỗi nhánh một lượt trên hàng int8 thắng ở bậc 2 |

**Cửa của từng nhánh**, chấm bằng mô phỏng ESP-PPQ của chính đồ thị sẽ xuất. Mô phỏng ấy được bản dò
(dưới) giữ khớp chip từng bit, nên số của nó là số của chip.

| Nhánh | Thước | Cửa |
|---|---|---|
| detection | AP mặt ≥ 38 px trên WIDER val | sụt dưới 1% so với Q0 |
| antispoof | AUC trên CelebA-Spoof `test:10:` (39.072 mặt, cắt bằng nhánh detect như kiosk); kèm 87 khung OV5640 của `test_device` ở ngưỡng `live_min` 500‰ | AUC sụt dưới 1% so với Q0, **và** trên 87 khung chặn đủ mọi khung giả, giữ không ít mặt thật hơn Q0 — APCER là điều kiện bắt buộc (§1.1). LCC-FASD evaluation, SynthASpoof test, NUAA và Axon chấm cùng ngưỡng ấy, ghi cạnh để đọc, không chặn |
| recognition | TAR@FAR 1e-3 trên CFP-FP, thước chọn checkpoint của nhánh; kèm LFW, AgeDB-30 | sụt dưới 1% so với Q0 |

**Luật chọn hàng: chất lượng trước, rồi tới giờ.** Trong các hàng đạt cửa, hàng chọn là hàng có thước
chính cao nhất. Một hàng khác chỉ thay nó khi thước chính kém không quá **một bước phân giải** của
thước — detection 0,1 điểm AP, recognition 0,1 điểm TAR, anti-spoof 0,001 AUC — **và** chạy nhanh hơn
trên chip. Bản vá xuất không đổi số nguyên (dưới) nên bật ở mọi hàng của nhánh. Bản vá **làm tròn** thì
đổi số nguyên, nên không bao giờ bật cho cả nhánh. Các bản vá ấy **xếp chồng** theo thứ tự khai ở
`rounding_patches`: `make quant-variants` dựng từ hàng tốt nhất các **hàng biến thể** `<hàng>+p1`,
`<hàng>+p1+p2`…, mỗi hàng thêm một bản vá trên hàng trước, cùng số nguyên trọng số với hàng gốc nhưng mô
phỏng và xuất đúng như chip tính khi có các bản vá ấy, rồi chấm bằng cùng thước. Bản vá nào phải đổi cấu
hình lượng tử thì viết lại đồ thị một lần lúc dựng hàng của nó. Luật trên tự quyết biến thể nào thay hàng
gốc. Giờ của các hàng vì thế khác nhau ở lớp int16 và ở bản vá làm tròn. Giờ đo bằng bản dò trên
chính hàng ấy. Arena không phải cửa của ESP-DL (§3.8).

Một mạng đi từ torch tới chip qua `facepipe/compress/quant/`, mỗi file một bước:

1. `ptq_espdl.py` xuất ONNX qua `export/to_onnx.py` và giữ nó với torch bằng onnxruntime trên mẫu hiệu
   chuẩn đầu: lệch quá `onnx_rtol` của `quant.yaml` là từ chối;
2. `ptq_espdl.py`: ESP-PPQ lượng tử theo bậc 1–2, kèm lớp int16 khi bậc 3 khai. Mọi tensor ở cổng vào
   ra phải mang số mũ luỹ thừa 2. `Simulator` chạy đồ thị int8 trên máy tính, đúng số chip tính;
3. `mixed_espdl.py`, `qat_espdl.py`: bậc 3 và bậc 4. ESP-PPQ ghim lô 1 vào các `Reshape`, nên QAT học
   trên đồ thị dựng với lô lớn rồi chép tham số và số mũ sang đồ thị lô 1; hai đồ thị phải ra cùng
   đầu ra;
4. `export_espdl.py`: ghi `.espdl` kèm mẫu thử cho `model->test()` lấy từ **một khung OV5640 thật** của
   nhánh, không phải số ngẫu nhiên; ghi cả đồ thị native để bước sau đọc lại mà không lượng tử lại.
   Phép thụ động của ESP-PPQ (`Transpose`, `Reshape`, `Flatten`, `MaxPool`…) phải ra cùng số mũ với đầu
   vào, vì module esp-dl của chúng chỉ chép số nguyên; đồ thị trái điều này bị từ chối ngay lúc xuất.
   `espdl_shapes.py` phát lại `get_output_shape` của từng module esp-dl trên `.info` vừa xuất: chiều
   không dương, phép phát sóng ONNX từ chối hay `Reshape` lệch kích thước bị chặn trên máy tính, trước
   khi ghi flash. `export/espdl_op_check.py` đối chiếu op với `dl_module_creator.hpp` và các op
   `ai_engine` tự đăng ký.

`esp_ppq_patches.py` sửa lỗi của ESP-PPQ 1.3.11, chỉ cho nhánh khai nó trong `esp_ppq_patches` của
`quant.yaml`, ở mọi chỗ nhánh ấy dùng ESP-PPQ: lượng tử, mô phỏng, xuất. Mỗi bản vá ghi triệu chứng
trên board và có test ghim nó. Bản vá ở bước xuất chỉ bỏ việc thừa ESP-PPQ để lại cho chip, **không đổi
một số nguyên nào** của đồ thị: test so số nguyên của bản xuất có và không có bản vá. Bản vá làm tròn
khai ở `rounding_patches`, không bao giờ ở `esp_ppq_patches` (`ptq_espdl.block` từ chối), và luôn kèm
phần mô phỏng phép làm tròn mới, để thước chấm đúng số nguyên chip ra. Viết lại mạng
trước khi lượng tử phải ra cùng số nguyên với bản chưa viết lại khi lượng tử bằng chính các bậc của
thang (`same_integers`): bias correction của ESP-PPQ hiệu chỉnh theo khối op, nên thêm hay bớt op có
thể đổi số nguyên dù phép tính không đổi. Viết lại nào không qua được phép so ấy thì làm ở bước xuất.
Bản vá mô phỏng chép theo **mã máy** của nhân esp-dl (`xtensa-esp32s3-elf-objdump` trên ELF của bản
dò), không theo mã C: esp-dl dựng với `-ffast-math -O3`, nên trình biên dịch đổi thứ tự phép float, gộp
nhân-cộng và đổi phép chia thành nhân nghịch đảo.

| Bản vá xuất | Nhận đồ thị chỗ nào | Vì sao số nguyên không đổi |
|---|---|---|
| `cache_sized_convolutions` | tích chập 1×1 mà trọng số lấp đầy cache dữ liệu 64 KB | cắt theo kênh ra thành từng lát nửa cache, giữ trong một op `ConvSlices`: mỗi lát chạy đúng nhân esp-dl của nó và ghi thẳng vào phần kênh của mình trong tensor ra, nên không còn `Concat` chép lại; mỗi kênh ra vẫn là đúng phép tính ấy |
| `padded_channels` | tích chập nhóm 1 có số kênh ra không chia hết cho 16, mà kênh ấy chỉ đi qua op giữ 0 thành 0 theo từng kênh (depthwise, `PRelu`, `Relu`, `LeakyRelu`, `Clip` có 0 trong khoảng) rồi vào tích chập nhóm 1, và không tensor nào trên đường là đầu ra đồ thị | đệm số kênh ấy lên bội 16: kênh thêm có bộ lọc, bias và alpha bằng 0, depthwise nhận thêm nhóm, tích chập cuối nhận cột trọng số 0. Kênh thêm luôn bằng 0 nên không góp vào tổng nào, và số mũ theo tensor không đổi vì 0 không đổi giá trị lớn nhất |
| `channel_conv` | khối ECA: `Squeeze → Transpose → Conv` 1-D không bias trên một kênh `→ Transpose → Unsqueeze`, chạy trên vector C kênh ra từ `GlobalAveragePool` | cả chuỗi thành một op `ChannelConv` của `ai_engine`: tích chập 1-D dọc trục kênh, cùng trọng số, cùng lưới và cùng phép làm tròn half-up của nhân esp-dl. Tensor 1×1×C có cùng thứ tự byte ở NCHW lẫn NHWC, nên bước bố trí xếp op ấy như op thụ động và không chèn `Transpose` nào |
| `spatial_mean` | `ReduceMean` int8 theo tensor, giữ 4 chiều, lấy trung bình trên đúng hai trục không gian của một tensor có số kênh chia hết cho 16 và H·W ≤ 4.095: khối SE của spoof, 3 chỗ. `ReduceMean` của esp-dl cộng bằng vòng C tổng quát có bước nhảy, ~10 chu kỳ một phần tử, 1,9 ms cho 3 op (`latency.md` §14.15) | op thành `SpatialMean` của `ai_engine`: nhân PIE cộng tổng của `avg_pool2d` esp-dl cộng mỗi 16 kênh qua mọi điểm vào QACC bằng `EE.VMULAS.S8.QACC` với vector 1, tổng đúng vì 128·H·W < 2^19; rồi mỗi kênh tính đúng biểu thức float của `ReduceMean` esp-dl, `round(tổng · scale vào / số điểm · scale ra)` bằng chính `dl::tool::round`, bão hoà int8. Cùng tổng, cùng thứ tự phép float, cùng phép làm tròn, nên số nguyên không đổi |
| `im2col_convolutions` | tích chập nhóm 1, nhân lớn hơn 1×1, dilation 1, số kênh vào không chia hết cho 16 còn số kênh ra chia hết cho 16: tích chập đầu 3×3 bước 2 trên ảnh RGB của cả ba nhánh, chạy đường không căn của esp-dl ở 0,8–1,0 chu kỳ một phép nhân-cộng. Thêm: `Clip` là đầu đọc duy nhất của tích chập ấy với cùng điều kiện như ở `pointwise_depthwise`: ReLU6 sau tích chập đầu của detect | trọng số `[N, C, kh, kw]` xếp lại thành `[N, P, 1, 1]` theo thứ tự hàng, cột, kênh của ô kh×kw, với P là kh·kw·C đệm 0 lên bội 16 (27 → 32), trong một op `ConvIm2col`: module gom ô kh×kw×C của từng điểm ra thành một vector P kênh (điểm ngoài ảnh là 0, đúng như pad), rồi một nhân PIE chạy cả hàng ra, làm đúng các lệnh của nhân 1×1 căn 16 của esp-dl cho từng điểm: bias nạp vào QACC, `EE.VSMULAS.S8.QACC` qua P kênh, làm tròn half-up, `EE.VRELU.S8` hoặc `EE.VPRELU.S8`. Mỗi tổng vẫn là đúng các tích cũ cộng thêm các tích với 0, cùng bias, cùng phép làm tròn và cùng kích hoạt đã gộp. Ô 3×3 trên 3 kênh, tích chập đầu của cả ba nhánh, thì không gom: mỗi hàng của ô là 9 byte liền nhau trong một hàng ảnh, nên một nhân PIE thứ hai nạp thẳng ba hàng ấy, mỗi hàng một lần nạp lệch 16 byte (`EE.LD.128.USAR.IP` rồi `EE.SRC.Q`), rồi chạy `EE.VSMULAS.S8.QACC` trên đúng 27 làn có ảnh và bỏ 5 cột trọng số đệm 0. Hàng ảnh được chép vào hàng đệm có viền 0, nên điểm ngoài ảnh vẫn đọc 0; tổng chỉ thiếu các tích với 0. Ở detect, bước gom ô bằng C và lượt ghi ra PSRAM tốn ~320 trong ~370 chu kỳ một điểm ra (`latency.md` §14.12). `Clip` thoả điều kiện thì op nuốt nó như `PointwiseDepthwise`: ReLU gộp, rồi `EE.VMIN.S8` kẹp ở `đỉnh` trong cùng nhân |
| `mul_add` | `Add` có một đầu vào là đầu ra của một `Mul` chỉ `Add` ấy đọc, cả hai op int8 theo tensor và cùng một số mũ ở đầu ra `Mul`, đầu vào kia của `Add` và đầu ra `Add`: cổng ECA nhân vào nhánh residual của recog, 12 chỗ, và của spoof, 3 chỗ | cặp thành một op `MulAdd` của `ai_engine` chạy cả tensor trong một vòng PIE, tích không bao giờ ra PSRAM. Với mỗi 16 kênh của mỗi điểm ảnh, vòng ấy làm đúng các lệnh mà nhân int8 của esp-dl làm: `EE.VMULAS.S8.QACC` nhân x với cổng rồi làm tròn half-up về lưới ra bằng chuỗi `EE.SRCMB.S8.QACC` của nhân Mul, và `EE.VADDS.S8` cộng bão hoà như nhân Add trên ba lưới bằng nhau, nên số nguyên không đổi. Khi ESP-PPQ đặt một `RequantizeLinear` theo tensor trước residual mà chỉ `Add` ấy đọc (3 chỗ ở recog), `MulAdd` đọc residual trên lưới gốc và đổi lưới trong cùng vòng như nhân `requantize_linear` mà `RequantizeLinear` gọi qua `TensorBase::assign`: nạp vào QACC rồi làm tròn khi dịch phải, nhân với 2^k rồi bão hoà khi dịch trái; op ấy cũng bỏ được |
| `pointwise_depthwise` | tích chập 1×1 nhóm 1, bước 1, không pad, int8 theo tensor, mà đầu đọc duy nhất là một depthwise k×k int8 theo tensor; tensor giữa không là đầu ra đồ thị, và op 1×1 chưa bị bản vá khác nhận (lát, im2col): khối mở rộng → depthwise của recog và spoof, pointwise → depthwise của detect. Kênh giữa không chia hết cho 16 cũng nhận: 9 cặp đầu ra `cls`, `bbox`, `kps` của detect (64 → 1, 4, 10 rồi depthwise ra thẳng đầu ra đồ thị), chạy đường không căn của esp-dl ở 1,3–300 chu kỳ một phép nhân-cộng, ~3,6 ms cả cụm (`latency.md` §14.15); `padded_channels` không đệm được vì đường kênh ấy kết thúc ở đầu ra đồ thị. Depthwise đọc tensor giữa từ PSRAM chạy 0,9–1,0 chu kỳ một phép nhân-cộng, còn khi tensor vừa cache thì 0,6–0,7 (`latency.md` §14.7). Thêm: `Clip` là đầu đọc duy nhất của depthwise ấy, cùng một lưới ở đầu ra depthwise, đầu vào và đầu ra `Clip`, và bảng tra int8 ESP-PPQ dựng cho nó trùng từng giá trị với `max(0, min(x, đỉnh))`: ReLU6 sau 17 cặp của detect, mỗi cái chạy riêng bằng bảng tra và đọc ghi lại cả tensor qua PSRAM. Thêm: tích chập 1×1 chiếu, nhóm 1, bước 1, không pad, int8 theo tensor, là đầu đọc duy nhất của depthwise, trên kênh căn 16, trọng số mở rộng cộng trọng số chiếu không quá nửa cache dữ liệu, và tensor ra depthwise lớn hơn cả cache: `conv_23` và 4 khối `conv_3` của recog, 28×28×128. Tích chập chiếu đứng riêng đọc lại cả tensor ấy từ PSRAM, một nửa giờ của nó là dòng cache nạp vào (`latency.md` §14.8); tensor vừa cache thì nó đọc từ cache, như ở mọi khối của spoof (`latency.md` §14.10). Thêm: `MaxPool` 2×2 bước 2, không pad, `ceil_mode` 0, là đầu đọc duy nhất của op ghép ấy, cùng một lưới vào và ra, op không mang phần chiếu: sau `stages.0/unit` (60×80×16) và `stages.2/unit2` (30×40×64) của detect. Mỗi `MaxPool` ấy đọc lại 77 KB mà op trước vừa ghi ra PSRAM, 1,5–1,6 ms, trong khi phần tính chỉ là `EE.VMAX.S8` (`latency.md` §14.14) | cặp thành một op `PointwiseDepthwise` của `ai_engine` chạy theo dải hàng: mỗi dải tính đủ các hàng tensor giữa mà dải hàng ra của depthwise cần vào một vùng đệm nằm trong cache dữ liệu, rồi chạy depthwise từ vùng đệm ấy; hai dải liền nhau dùng chung k − s hàng, chép lên đầu vùng đệm chứ không tính lại. Mỗi phần tử vẫn do đúng nhân esp-dl của nó tính trên đúng các số ấy, số mũ của tensor giữa đi theo op: một điểm ra chỉ đọc ô k×k của nó, nên chỗ cắt dải không đổi số nào, và pad trên, dưới chỉ đặt cho dải chạm mép. `Clip` thoả điều kiện thì op nuốt luôn: depthwise chạy với ReLU gộp (`max(0, ·)` trước hay sau làm tròn ra cùng số nguyên), rồi mỗi dải ra kẹp ở `đỉnh` khi còn trong cache. Bảng tra đã trùng công thức ấy ở cả 256 giá trị vào, nên đầu ra trùng từng số với `Clip` đứng riêng. Tích chập chiếu thoả điều kiện thì op nuốt nó: depthwise ghi dải ra vào vùng đệm thứ hai, tích chập chiếu đọc từ đó bằng đúng nhân esp-dl của nó, số mũ của tensor ra depthwise đi theo op. Mỗi điểm ra của tích chập 1×1 chỉ đọc một điểm vào, nên cắt theo dải không đổi số nào. Trọng số của khối lớn hơn nửa cache thì mỗi dải nạp lại cả hai bộ từ PSRAM, đắt hơn phần tensor tiết kiệm; tensor vừa cache thì không có gì để tiết kiệm mà mỗi dải thêm một lần gọi nhân. Hai loại khối ấy giữ tích chập chiếu riêng. `MaxPool` thoả điều kiện thì op nuốt nó: depthwise ghi dải ra, chẵn hàng, vào vùng đệm thứ hai như khi có phần chiếu, kẹp ở đó nếu có `clip_max`, rồi lấy max 2×2 bằng `EE.VMAX.S8` sang các hàng của tensor ra; tensor đủ cỡ không bao giờ ra PSRAM. Max của các số nguyên trên cùng một lưới là một trong chính các số ấy, nên đầu ra trùng từng số với `MaxPool` đứng riêng. Kênh giữa không căn 16 thì module đệm lúc dựng: trọng số và bias của hai tích chập chép sang bản 16 kênh, kênh thêm bằng 0 (ESP-PPQ lưu trọng số 1×1 không căn theo [n][c], depthwise theo [9 ô][n], bias int32 thô), cặp chạy như cặp căn 16 với dải ra ở vùng đệm thứ hai, rồi chỉ N kênh thật của mỗi điểm sang tensor ra. Kênh thêm bằng 0 không góp vào tổng nào, nên N kênh thật trùng từng số với hai tích chập đứng riêng |

| Bản vá làm tròn | Nhận đồ thị chỗ nào | Chip tính khác chỗ nào, mô phỏng theo thế nào |
|---|---|---|
| `fused_prelu` | `PRelu` là đầu đọc duy nhất của một `Conv` 2-D int8, alpha int8 theo từng kênh trên lưới số mũ âm, và đầu ra `Conv`, đầu vào lẫn đầu ra `PRelu` cùng một lưới | cặp thành một op `ConvPRelu`. Nhân int8 của esp-dl trên S3 làm tròn tích chập half-up ra int8 theo số mũ đầu ra, rồi áp `EE.VPRELU.S8`: tích int8 của giá trị âm với alpha **dịch phải**, tức làm tròn xuống (bản dò khớp từng bit, `latency.md` §14.3). Op `PRelu` đứng riêng lại tính bằng `vmulas` rồi làm tròn half-up như ESP-PPQ, nên gộp đổi số ở nhánh âm. Mô phỏng của bản vá làm tròn xuống nhánh âm của đúng các `PRelu` ấy, gradient đi thẳng qua cho QAT |
| `clip_as_relu` | `Clip` từ 0 là đầu đọc duy nhất của một `Conv` int8, cùng một lưới ở đầu ra `Conv`, đầu vào và đầu ra `Clip` | thành `Relu`, mà ESP-PPQ gộp vào `Conv`: nhân esp-dl không có cận trên, nên đầu ra bão hoà ở đỉnh int8 của lưới (7,94 ở lưới 2^-4 của ReLU6) thay vì cắt ở cận trên. `Clip` đứng riêng chạy bằng bảng tra từng giá trị và đọc ghi lại cả tensor qua PSRAM. Mô phỏng của bản vá bỏ cận trên của đúng các `Clip` ấy |
| `prelu_on_input_grid` | `PRelu` mà `fused_prelu` chỉ từ chối vì lưới đầu ra mịn hơn lưới của `Conv` (17 cái, đều mịn hơn 1 bậc, riêng một cái 2 bậc) | dời lưới đầu ra về lưới đầu vào, rồi tính lại tham số bị động (bias của tích chập phía sau) như ESP-PPQ tính lúc lượng tử. Đầu ra mất bước mịn ở mặt dương, đổi lấy việc `fused_prelu` gộp được nó. Đổi cấu hình lượng tử nên viết lại đồ thị lúc dựng hàng, và chỉ đứng sau `fused_prelu` trong `rounding_patches` |

Module `Conv` của esp-dl 3.3.11 dựng tham số nhân với con trỏ alpha để trống ("Do not support PReLU"),
dù nhân S3 có PReLU. `ConvPRelu` vì thế là module của `ai_engine` (§4.5.6): nó dựng tham số qua
`ConvOpArgs` công khai rồi điền con trỏ alpha và số mũ của nó, chạy cả tích chập thường lẫn depthwise.
`ConvSlices` cũng là module của `ai_engine`: với mỗi lát nó dựng `ConvOpArgs` trên một khung nhìn vào tensor
ra (con trỏ dời tới kênh đầu của lát, bước nhảy giữa hai điểm ảnh bằng tổng số kênh), nhận cả alpha của
từng lát khi lát đã gộp PReLU. `ChannelConv` chạy tích chập 1-D của ECA trên C giá trị liền nhau bằng C
thuần, tối đa vài trăm phép nhân-cộng, làm tròn half-up rồi bão hoà int8 như nhân esp-dl. `ConvIm2col`
dựng `ConvOpArgs` một lần mỗi lượt cho tích chập 1×1 từ một hàng đệm P kênh sang một hàng của tensor ra để lấy
số dịch, bias và alpha, rồi với mỗi hàng ra chép các ô kh×kw×C vào hàng đệm và gọi một lần
`conv_row_s8_esp32s3.S` của `ai_engine` cho cả hàng: shell của esp-dl gọi nhân 1×1 một lần cho mỗi điểm, nạp lại
tham số và dựng lại hằng làm tròn mỗi lần. Với ô 3×3 trên 3 kênh, module giữ ba hàng đệm thay cho hàng ô: mỗi hàng
đệm là 16 byte 0, một hàng ảnh căn 16, rồi ít nhất 32 byte 0 cho lần nạp lệch cuối hàng; hàng iy nằm ở hàng đệm
iy mod 3, hàng ngoài ảnh để 0. Mỗi hàng ra chép các hàng ảnh còn thiếu bằng nhân chép 16 byte của esp-dl, rồi gọi
một lần hàm 3×3×3 trong cùng tệp `.S` với con trỏ ba hàng và bước s·C byte một điểm. Hàng ô hay hàng đệm đều căn
16 byte ở PSRAM, vừa trong cache dữ liệu, xin một lần khi esp-dl tính shape lúc dựng model. `SpatialMean` dựng tham số
pool của cả tensor một lần như `GlobalAveragePool` của esp-dl, gọi một lần `dl_tie728_s8_avg_pool2d_hwc_sum` (nhân
cộng tổng mà `avg_pool2d` gọi, khai ở `dl_base_tie728.h`), đọc 8 làn 20 bit ở mỗi nửa QACC nó đổ ra, rồi tính từng
kênh bằng C. `MulAdd` tính số dịch
của tích và của residual từ số mũ của bốn tensor một lần ở lượt chạy đầu, rồi gọi một lần `mul_add_s8_esp32s3.S`
của `ai_engine` cho cả tensor. Gọi `elemwise_mul`, `requantize_linear` và `elemwise_add` của esp-dl theo từng hàng
thì chậm hơn ba op rời (`latency.md` §14.7): vòng elementwise của esp-dl gọi nhân một lần cho mỗi điểm ảnh.
`PointwiseDepthwise` dựng tham số nhân của tích chập 1×1 và của depthwise một lần ở lượt chạy đầu, rồi với mỗi dải
chỉ dời con trỏ và số hàng: 1×1 từ các hàng vào sang vùng đệm, depthwise từ vùng đệm sang các hàng ra, pad trên và
dưới chỉ ở dải chạm mép. Hai tích chập 1×1 của op, cái sinh dải và cái chiếu, chạy cả dải trong một lần gọi
`conv_row_s8_esp32s3.S`, mỗi điểm ảnh của dải là một hàng ô C kênh: cùng các lệnh của nhân 1×1 căn 16 của esp-dl,
mà shell của esp-dl gọi một lần cho mỗi điểm (`latency.md` §14.12). Khi op mang phần chiếu, depthwise ghi các hàng
ra của dải vào vùng đệm thứ hai, rồi tích chập chiếu chạy từ đó sang các hàng của tensor ra. Khi op mang
`clip_max`, các hàng ra của dải vừa ghi được kẹp ở đó bằng `EE.VMIN.S8`, 16 byte một lệnh, trong
`clamp_s8_esp32s3.S` của `ai_engine`: esp-dl 3.3.11 không có phép min int8 PIE nào cho S3 gọi được từ ngoài. Khi op
mang `max_pool`, dải ra depthwise giữ số hàng chẵn và nằm ở vùng đệm thứ hai; sau phép kẹp, `max_pool_s8_esp32s3.S` của
`ai_engine` lấy max 2×2 của từng cặp hàng sang một hàng của tensor ra trong một lần gọi cho cả dải. Kênh giữa
không căn 16 thì op dựng bản đệm 16 kênh của trọng số và bias ở PSRAM ở lượt chạy đầu, và sau mỗi dải chép N kênh
thật của từng điểm từ vùng đệm thứ hai sang tensor ra. k − s hàng
chung của hai dải liền nhau chép lên đầu vùng đệm bằng nhân chép 16 byte của esp-dl, từng khúc không chồng nhau:
`memmove` của ROM chép 12 chu kỳ một byte. Mỗi dải giữ đủ hàng cho số hàng ra trong một phần tám cache dữ liệu,
tối thiểu k hàng: dải nửa cache tranh cache với chính các hàng vào và ra nó đọc ghi, nên tích chập 1×1 chậm hơn op
rời (`latency.md` §14.8). Hai vùng đệm căn 16 byte ở PSRAM, một cho tensor giữa và một cho hàng ra depthwise trước
tích chập chiếu hay phép max, dùng chung cho mọi op ấy của mọi model, xin lúc tính shape và lớn theo dải lớn nhất:
esp-dl chạy từng module một, và chỉ `ai_task` gọi model (§5.2). Cả sáu module chỉ chạy đơn lõi (§5).
`espdl_model.cpp` đăng ký các module ấy sau module của esp-dl, trước model đầu tiên; mỗi module chỉ lộ hàm
dựng của nó qua header riêng. Bản dò dựng `dl::Model` trực tiếp nên gọi cùng hàm đăng ký. `espdl_op_check.py` nhận op ấy vì `ai_engine` tự đăng ký nó, cạnh
các op của `dl_module_creator.hpp`.

**Quy trình đưa một model lên chip**, nhánh nào cũng vậy. Mỗi bước là một lệnh make có điều kiện qua;
chưa qua thì không sang bước sau. Số đo ghi ngay vào `docs/measurements/` (`latency.md` cho giờ,
`<nhánh>/quant_ladder.md` cho chất lượng), mỗi bước một commit. Bước của thang và bản dò chạy trong một
scope systemd có trần `ML_MEM_MAX` của `Makefile`: bước nào vượt trần thì chỉ nó chết, còn máy WSL 10 GB
không sập theo. Thước đọc tập chấm theo lô, không bao giờ giữ cả một tập ở float32.

1. **Đúng: chip tính như mô phỏng.** `make quant-timing BRANCH=<nhánh> RUN=<run>`, rồi
   `make ai-unit BRANCH=<nhánh> RUN=<run> ROW=timing`. Qua khi model nạp được, `model->test()` khớp ở cả
   đồ thị lẫn mọi bản cắt (`probe.cuts`), và đồ thị khớp mô phỏng **từng bit** trên mọi khung thật của
   bản dò (`probe.frames`). `model->test()` của esp-dl so tensor int8 với sai số 5e-5, tức khớp tuyệt
   đối; chỉ tensor int16 được lệch một bước. Lệch thì chia đôi bằng các bản cắt (`CUT_RANGE`) tới op
   đầu tiên lệch: op esp-dl tính khác ESP-PPQ thì sửa mô phỏng trong `esp_ppq_patches.py`, op esp-dl
   không có thì viết lại mạng mà không đổi phép tính float.
2. **Nhanh: lặp `make speed BRANCH=<nhánh> RUN=<run>`.** Chuỗi ấy lượng tử hàng `timing`, chạy bản dò
   trên board, in bảng xếp hạng và dừng ở bước đầu tiên không qua:
   1. Hàng `timing` (min-max, không equalization, không bias correction) lượng tử nhanh; giờ trên chip
      chỉ phụ thuộc cấu trúc đồ thị nên đo bằng nó là đủ. Bản dò in thời gian từng module bằng
      `profile_module` của esp-dl, và bộ nhớ model chiếm (RAM nội, PSRAM, flash) bằng `profile_memory`. Hàng ấy hiệu chuẩn trên chính dữ liệu thật của thang: lưới hiệu
      chuẩn bằng nhiễu có thể không chạm giá trị nào sát nửa bước, nên che mất lỗi mô phỏng. Sau lượt
      chính, bản dò chạy lại các khung thật với autoload của cache dữ liệu bật (nạp trước dòng PSRAM kế
      tiếp khi trượt, 1 rồi 4 dòng, và cả khi trúng, 4 dòng), chỉ để đo: ESP-IDF mở lại cache với autoload tắt và cấm
      ứng dụng gọi các hàm ấy, nên firmware sản phẩm không bật. Lượt đo ấy in giờ và số giá trị lệch mô
      phỏng, không là điều kiện qua.
   2. `espdl_profile.py` (`make ai-profile`) đọc bảng ấy cùng `.espdl` đã chạy: thời gian theo loại op,
      module chậm nhất, chu kỳ trên mỗi phép nhân-cộng của từng tích chập. Nó gắn nhãn các đường chậm
      của esp-dl trên S3, mỗi nhãn kèm bản vá xử lý nó: số kênh không chia hết cho 16, trọng số tích
      chập lớn hơn cache dữ liệu 64 KB, `Transpose` và `RequantizeLinear` do bước xuất chèn.
      `ALL=1` in **mọi** module chứ không chỉ những cái chậm nhất, cùng bảng theo lớp kernel: tích chập
      đầu 3 kênh, pointwise, depthwise và tích chập thường theo cỡ và bước, mỗi lớp tách căn hay lệch 16
      kênh, rồi từng loại op khác. Mỗi lớp có tổng giờ, tỉ trọng, chu kỳ trên phép nhân-cộng thấp nhất,
      giữa và cao nhất, và phần giờ bớt được nếu mọi module của lớp chạy bằng module nhanh nhất cùng lớp.
      Bảng ấy là danh sách việc của bước 3–4: không lớp nào bị bỏ qua chỉ vì không lọt top.
   3. Bật bản vá của nhãn trong `esp_ppq_patches` của nhánh, chạy lại chuỗi. Giữ bản vá khi bản dò vẫn
      khớp từng bit **và** giờ giảm. Nhãn trỏ tới bản vá làm tròn thì bản vá vào `rounding_patches`:
      `make quant-timing` dựng thêm `timing+p1`, `timing+p1+p2`… theo cùng cách xếp chồng, để bản dò
      (`ROW=timing+…`) kiểm từng bit và đo giờ từng nấc, còn thước cân chúng ở bước 3.
   4. Nhãn không có bản vá thì viết lại mạng; `make quant-same-int8 BRANCH=<nhánh> RUN=<run>
      AGAINST=<commit>` phải báo 0 số lệch.
   5. Dừng khi bảng xếp hạng chỉ còn nhãn không có bản vá.
3. **Chất lượng.** `make quant-ptq BRANCH=<nhánh> RUN=<run>` dựng bậc 1–2 và chấm cả bốn cách hiệu chuẩn
   bằng thước của nhánh, cạnh Q0; `make quant-int16` rồi `make quant-qat` dựng bậc 3 và 4;
   `make quant-variants` dựng hàng biến thể của mỗi bản vá làm tròn trên hàng tốt nhất.
   `make quant-choose` áp luật chọn: in mọi hàng trong một bước của hàng đầu kèm giờ trên chip, và
   báo hàng nào còn phải dò trước khi chọn được.
4. **Chốt.** Bản dò chạy trên hàng đã chọn (`ROW=<hàng>`, không phải `timing`): khớp từng bit, giờ và
   PSRAM ghi vào `latency.md`. ADR của nhánh ghi bậc đã chọn kèm bảng đối chứng.
   `make quant-deploy BRANCH=<nhánh> RUN=<run> ROW=<hàng>` chép `.espdl` vào `firmware/models/<nhánh>/` và
   khoá lock qua `update_lock.py`; `make pack` đưa nó lên board.

**Bản dò ghi đè board.** Nó nạp app dò vào `ota_0` và ảnh dò vào hai ngăn model, nên một phiên dò mở
bằng `make board-save` và đóng bằng `make board-restore`: bootloader, bảng phân vùng, `otadata`, hai ngăn
app và hai ngăn model về đúng byte cũ. NVS không bao giờ được lưu hay trả lại, vì một `boot_count` cũ
làm `local_id` lặp (§6.2.5); `storage` chỉ trả lại khi phiên có nạp app parity (§4.2).

Mỗi nhánh vào quy trình qua ba móc ở `tasks/<nhánh>/quant.py`: `calibration_batches` (dữ liệu hiệu
chuẩn), `probe_inputs` (khung OV5640 thật của `test_device`, cắt và chuẩn hoá đúng như firmware: letterbox
cho detection, crop 2,7× cho antispoof, căn 5 điểm cho recognition) và `score` (thước của nhánh trên một
`Simulator`). Phần chung — các bậc, `<run>/int8/ladder.yaml`, đồ thị từng hàng ở `<run>/int8/<hàng>/` —
nằm ở `compress/quant/ladder.py`; bản dò ở `compress/quant/probe.py`.

Cấu hình thang ở `configs/common/quant.yaml`: khối mặc định, hàng `timing`, và một khối mỗi nhánh (ghi
đè bậc, những gì thang đem ra thử, `esp_ppq_patches`, `probe`; hàng đã chọn ghi ở `contracts/models.lock.json` và ADR của nhánh, khoá `chosen` để trống). Run là bất biến (§4.4),
nên thang không đọc mục `quant` của run.

Mỗi hàng ghi một dòng vào `docs/measurements/<nhánh>/quant_ladder.md`:

| Hàng | Thước của nhánh | Δ so với Q0 | Kích thước `.espdl` | PSRAM của model | Giờ trên chip | Bản dò |
|---|---|---|---|---|---|---|

Dòng TFLM giữ khuôn cũ của bảng ấy (accuracy, Δ, `.tflite`, head arena, giờ trên chip).

**So bằng accuracy sau INT8 trên tập `test_device`** khi nhánh có thước trên đó, không phải accuracy
FP32 trên val. Cái chạy trên board mới là cái tính.

---

### 3.8 Arena dùng chung — công thức đúng

**Mục này chỉ áp cho runtime TFLM.** ESP-DL không có arena để chia: mỗi `dl::Model` tự lập kế
hoạch bộ nhớ cho chính nó và không nhận buffer từ ngoài, nên bộ nhớ của ba model **cộng dồn** —
đo ở `ram.md`, ngân sách ở §6.3. `arena_hint` của entry `.espdl` là 0 (§6.2.2).

TFLM chia arena làm hai vùng, và chỉ một trong hai vùng dùng lại được:

| Vùng | Chứa gì | Khi 3 model dùng chung 1 `MicroAllocator` |
|---|---|---|
| **Tail** (persistent) | Metadata `TfLiteTensor`, dữ liệu node/registration, variable tensor — sống suốt vòng đời model | **Cộng dồn**. Mỗi model xếp chồng lên nhau, không nhả ra |
| **Head** (non-persistent) | Activation, scratch buffer — chỉ sống trong một lần `Invoke()` | **Dùng chung, lấy `max`**. Đúng vì 3 model chạy tuần tự |

```
arena_total  =  tail_det + tail_spoof + tail_recog  +  max(head_det, head_spoof, head_recog)
```

Cách làm: tạo **một** `MicroAllocator::Create(arena, size)` rồi truyền **cùng con trỏ allocator đó** vào cả 3 `MicroInterpreter` (constructor có overload nhận `MicroAllocator*`). Không tạo 3 buffer rời, cũng không hủy/tạo lại interpreter mỗi lần đổi model.

Tail nhỏ hơn head nhiều — cỡ vài chục KB mỗi model (metadata theo số tensor và số node), còn head là nơi activation nằm. Nhưng tail **không** biến mất khi đổi model, nên đừng bỏ qua nó khi tính ngân sách.

**Hệ quả cho dự án này**, sau khi đo thật (`docs/measurements/arena.md`): chốt **hai arena**, chia theo **tần suất chạy**, và **cả hai nằm ở PSRAM** cho tới khi model đủ nhỏ:

| Arena | Ở đâu | Dùng cho | Kích thước |
|---|---|---|---|
| `arena_fast` | **PSRAM**, align 16 B; `AI_ARENA_FAST_INTERNAL` đổi sang SRAM nội | **detect một mình**, `MicroAllocator` riêng | `tail_det + head_det` = **189.628 B** đo thật |
| `arena_big` | **PSRAM**, align 16 B | **anti-spoof + recognition**, dùng chung 1 `MicroAllocator` | `Σ tail + max(head)` = **995.196 B** trên cặp `0118` + `2106` của bộ đối chứng TFLM (E9-T51); cặp `1050` + `1750` ngày 18/09 cần 748.524 B, student width 32 chỉ cần 422.764 B, bản hai backbone từng chiếm 823.148 B |

Vẫn là hai arena dù cùng ở PSRAM: `arena_big` gộp được vì spoof và recog chạy nối nhau **sau khi** detect xong, nên `head` của chúng chồng lên nhau an toàn. detect chạy mỗi frame, không chia `head` với ai.

Ba số đo dẫn tới cách chia này:

1. **SRAM chỉ mua được 4–10%.** Đưa toàn bộ activation của detect và spoof về SRAM nội chỉ cắt 1,9% của cả chuỗi. Băng thông PSRAM không phải nút thắt, phép tính trong kernel mới là.
2. **detect chạy mỗi frame, hai nhánh kia chạy mỗi lần có người.** Nên 10% của detect là 10% liên tục, còn 4% của spoof chỉ xuất hiện lúc có mặt. Chỗ SRAM đắt thì đưa cho thằng chạy nhiều nhất.
3. **spoof + recog gộp lại không vừa SRAM bằng cách nào cả.** Ép chúng vào `arena_fast` thì cả hai cùng trượt, và `arena_fast` phải phình tới mức không còn chỗ cho Wi-Fi lẫn stack task.

**Nhưng detect vẫn không được SRAM nội, vì hệ không trả nổi 224 KB.** Điểm 2 nói detect xứng đáng nhất, và nó vẫn đúng; thứ chặn lại là ngân sách §6.4:

| | `arena_fast` ở SRAM nội | `arena_fast` ở PSRAM |
|---|---|---|
| detect | 209,1 ms | 232,4 ms (**+23,3 ms**) |
| RAM nội trống sau khi nạp cả ba | 111 KB | **335 KB** |
| §6.4 còn phải chi | 267 KB | 267 KB |
| **Cân đối** | **−156 KB** | **+68 KB** |

Trong 267 KB đó có bounce buffer LCD — 40.960 B khi quyết định này được đo, 25.600 B từ 23/09 (§6.4) — **bắt buộc `MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL`** — không có đường đẩy sang PSRAM. Nên đây không phải chọn nhanh hay chậm mà là chọn chạy được hay không: **23,3 ms mỗi frame đổi lấy 224 KB**, và 23,3 ms đó chỉ là 1,3% của một lượt chấm công 1.758 ms.

`AI_ARENA_FAST_INTERNAL` giữ đường quay lại: model nhỏ đi tới mức 267 KB kia vừa chỗ thì bật `y` là detect về SRAM nội, không sửa một dòng code nào.

Ba con số `tail` và ba con số `head` phải đo thật ở E8, không suy ra từ `arena_used_bytes()` tổng.

**Không tách `head` và `tail`.** `MicroAllocator::Create` có bản nhận hai buffer rời, cho phép để `head` (activation) ở SRAM nội và `tail` (metadata) ở PSRAM. Đo rồi: cách đó thu về **1,9%** cả chuỗi trong khi vẫn ăn 158–229 KB SRAM nội, tức vẫn không lọt ngân sách §6.4 mà lãi thì bằng một phần ba của việc đặt cả arena vào SRAM. Nó là phương án ở giữa và **thua cả hai đầu**, nên `Arena` chỉ có một đường cấp phát duy nhất. Số đo ở `docs/measurements/latency.md`.

**Kích thước arena đến từ ảnh model, Kconfig là trần trên.** Mỗi entry của ảnh
`models_0` mang `arena_hint` — **số byte của arena mà model đó chạy trong**, đo ở
E8-T7 (§6.2.2). `ai_engine` đọc nó khi khác 0 và cấp đúng chừng ấy;
`AI_ARENA_FAST_KB` và `AI_ARENA_BIG_KB` chỉ còn là **cận trên**, và `arena_hint`
vượt trần thì `Arena` từ chối kèm log chứ không cấp thiếu rồi chết ở
`AllocateTensors`. Lý do là đổi model không được kéo theo `menuconfig` + build
lại: hai bản khác kích thước phải nạp được vào cùng một firmware, nếu không thì
A/B model ở §6.2.2 chỉ đúng trên giấy. `arena_hint` bằng 0 nghĩa là chưa đo —
khi đó dùng trần Kconfig như cũ.

**Nhánh dùng chung arena thì mỗi entry mang tổng của nhóm, firmware lấy `max`.**
`arena_hint` là **một số cho mỗi model**, mà spoof và recog **chung một**
`MicroAllocator`: 476.188 B của chúng là `Σ tail + max(head)` của **cặp**, không
tồn tại hai số cộng lại ra nó. Nên quy ước là mỗi entry trong nhóm ghi **cùng
một** con — tổng của nhóm — và `ai_engine` cấp cho mỗi arena:

```
arena_bytes = max(arena_hint của các nhánh dùng arena đó)
```

`max` của những số bằng nhau là chính nó, nên nhóm đủ nhánh thì ra đúng số đã đo.
Ảnh thiếu một nhánh của nhóm (§6.2.2 cho phép `count < 3`) thì `max` trả con của
nhánh còn lại, tức **cấp thừa** — vô hại ở PSRAM, trong khi cấp thiếu là chết ở
`AllocateTensors`. Chọn `max` thay vì thêm field `arena_group` vì field mới bắt
tăng `format_ver` và sửa `storage_format.h` mà không mua thêm gì: nhóm nào chung
arena đã là hằng số của kiến trúc, khai ở chính `ai_engine` (§4.5.5c).

**`arena_hint` ghi số `used` đo được, firmware làm tròn lên KB.**
`arena_used_bytes()` là **chặn dưới, không phải kích thước đủ**: TFLM cấp `tail`
từ đỉnh xuống và `head` từ đáy lên, nên đệm căn lề phụ thuộc chính địa chỉ và
kích thước của arena. Đo trên board: cấp cho detect **đúng** 189.628 B — con số
nó tự báo đã dùng — thì `AllocateTensors` **từ chối**, cấp 189.632 B thì chạy,
trong khi `arena_big` ở đúng `used` 476.188 B lại chạy được. Phần thiếu vừa nhỏ
vừa không đoán trước được, nên chỗ bù nằm ở `ai_engine`: nó làm tròn lên bội số
1 KB **sau** khi lấy `max`, rồi mới so với trần Kconfig. Đặt phần bù ở firmware
chứ không ở `update_lock` vì người ghi lock chỉ có số `used`, còn chỉ firmware
biết bộ cấp phát của mình cần đệm.

**`ai_engine_init()` phải chạy trước mọi driver** — ràng buộc còn nguyên kể cả khi arena ở PSRAM, vì `AI_ARENA_FAST_INTERNAL` có thể bật lại. Ràng buộc thật không phải tổng RAM nội còn trống mà là **một dải liền mạch**: `heap_caps_aligned_alloc` không ghép được nhiều mảnh rời. Đo trên board (`docs/measurements/arena.md`): xin sau `drv_camera_init()` thì còn 192 KB trống nhưng mảnh to nhất chỉ 143 KB, arena **lùi xuống PSRAM**; xin ngay sau `sys_storage_init()` thì còn 293 KB với mảnh liền đủ rộng. Arena là chỗ duy nhất trong hệ xin một dải lớn như vậy, nên nó xin đầu tiên.

### Pipeline train

```
[1] Kiến trúc (activation theo bảng §3 lớp 1, kênh bội 8, kiểm tra op của runtime)
         │  random init — KHÔNG load .pth có sẵn
         │  ngoại lệ: nhánh NHẬP trọng số (anti-spoof V1SE, recog FRBench) đi
         │  import_*.py → run đúng khuôn §4.2, rồi vào thẳng [3]
         ▼
[2] Train trên nhãn thật (task loss của nhánh, augment mô phỏng OV5640)
         │
         ▼
[3] Q0 — FP32  ──🔬 đo accuracy gốc, đây là trần để so
         │
         ▼
[4] Fold Conv+BN → Bias correction   (CLE chỉ khi nhánh đo được là có lợi, §3.7)
         │
         ▼
[5] TFLM: Q1 PTQ (calib 300 ảnh) · ESP-DL: thang bốn bậc (§3.7)
         │
    🔬 đạt cửa của nhánh (§3.7)?
         │
         ├──Không──→ ESP-DL: bậc kế của thang; hết thang thì thu nhỏ
         │           hoặc đổi kiến trúc, quay về [1]
         ▼ Có
[6] TFLM:   ONNX → onnx2tf → .tflite              ESP-DL: ONNX → ESP-PPQ → .espdl
                     ▼                                          ▼
[7] tflite_op_check.py — op có trong              espdl_op_check.py — op có trong
    MicroMutableOpResolver chưa?                      dl_module_creator.hpp chưa?
                     ▼                                          ▼
[8] Gộp 3 file của MỘT runtime thành 1 image cho partition `models_0` → flash
                     ▼
[9] 🔬 Trên board: arena_used_bytes, latency/op, RAM đỉnh, accuracy ảnh thật;
    ESP-DL thêm bản dò: model->test() và khung thật khớp mô phỏng từng bit
                     ▼
              Đạt? ──Không──► quay lại bước tương ứng (5 / 7 / 1)
                     ▼ Có
                   CHỐT
```

---

## 4. Cấu trúc repo

### 4.1 Tổng thể

```
esp32s3-face-attendance/
├── .github/
│   └── workflows/{contracts.yml, ml.yml, firmware.yml, backend.yml, frontend.yml, deploy.yml}
│                   ★ GitHub Actions CHỈ đọc .github/workflows ở gốc repo
├── .gitignore  ├── .gitattributes  ├── .editorconfig  ├── .pre-commit-config.yaml
├── README.md   ├── LICENSE         ├── Makefile
├── CLAUDE.md                       ★ quy tắc làm việc — gitignore, chỉ có ở máy local
│
├── contracts/     Hợp đồng dùng chung — nguồn sự thật duy nhất cho 3 khối
├── ml/            Python — train, quantize, export
├── firmware/      ESP-IDF — C + C++
├── hardware/      KiCad + datasheet — mạch thật mà firmware chạy trên đó
│   ├── README.md                    # mở bằng KiCad bản nào, đọc gì trước
│   ├── gen/{gen_sch.py, gen_pcb.py, gen_fp.py}  # ✅ SINH RA kicad/ và lib/ — nguồn thật
│   ├── kicad/{kiosk.kicad_pro, .kicad_sch, .kicad_pcb, fp-lib-table, sym-lib-table}  # ✅ text
│   ├── lib/{symbols/, footprints/}  # ✅ sinh từ gen/; kéo về thì kèm UPSTREAM.md
│   ├── export/                      # ✅ PDF/PNG cho báo cáo, đóng dấu git sha của §2
│   │   └── fab/                     # ❌ gitignore — Gerber + file khoan đem đặt in (make hw-fab)
│   ├── datasheets/                  # ❌ gitignore PDF — chỉ giữ INDEX.md
│   └── vendor/                      # ❌ gitignore — sơ đồ module hãng, giữ UPSTREAM.md
├── backend/       NestJS
├── frontend/      Next.js → Vercel
├── android/       Vỏ app Android (Trusted Web Activity) mở đúng frontend — §9.21.7
│   ├── twa-manifest.json            # ✅ nguồn thật: package, tên, icon, màu thanh hệ thống, domain
│   └── build.sh                     # dựng lại project Gradle bằng Bubblewrap rồi ký APK; project,
│                                    #   APK, keystore và mật khẩu ký đều gitignore
├── voice/         Giọng của kiosk: câu nhắc cho firmware và worker đọc tên, một image GPU (§6.2.8, §7.8)
│   ├── Dockerfile                   # môi trường dựng từ uv.lock; lệnh mặc định là worker
│   ├── docker-compose.yml           # worker chạy nền trên máy có GPU: restart, .env, volume cache model
│   ├── pyproject.toml, uv.lock      # đúng phiên bản môi trường OmniVoice của esp-sr, thêm sherpa-onnx
│   ├── .dockerignore                # context chỉ gồm pyproject, lock và hai script
│   ├── .env.example                 # VOICE_API_URL, VOICE_WORKER_TOKEN; .env thật ❌ gitignore
│   ├── gen_voice.py                 # bảy câu tiếng Việt, sáu câu tiếng Anh, hai thứ tiếng, một giọng → firmware/assets/sounds/
│   └── name_worker.py               # xin việc, sinh tên, Zipformer nghe lại, nộp (§7.8)
├── deploy/        Docker Compose, traefik — CHỈ hạ tầng chạy, KHÔNG chứa CI
├── tools/         Script ngang khối: gen_contracts · check_comments · hook_check_comments · check_layers
│                   · check_migrations · check_error_codes · check_plans · check_docs
│                   · check_routes · backfill · check_schematic · check_pcb
│                   · check_notice_kinds · gen_sw_words          ★ §9.21.4
│                   · check_commit_msg · release_notes           ★ §7.7
└── docs/
    ├── KE_HOACH_face_attendance_esp32s3.md      # kiến trúc — nguồn sự thật
    ├── TASKS.md                                 # backlog
    ├── DU_LIEU.md                               # dữ liệu đã tải và xử lí — số đo trên đĩa
    ├── FREERTOS.md                              # sổ kiểm lỗi đồng thời, soát lại mỗi khi thêm task
    ├── DPIA.md                                  # ★ đánh giá tác động Điều 24 — hồ sơ nộp được
    ├── adr/{0001-yunet-thay-ulfg.md, 0002-bo-knowledge-distillation.md, 0003-distill-chong-gia-tu-trong-so-nhap.md, 0004-v1se-thay-student-chong-gia.md, 0005-espdl-thay-tflm.md, 0006-hang-luong-tu-espdl.md}
    ├── measurements/{arena.md, latency.md, power.md, parity.md, ram.md}  # số 🔬 đo được trên board
    │                 runtime_compare.md   # sinh bằng make runtime-report (§3 lớp 5), không sửa tay
    │                 ├ voice.md                                  # clip tên: cỡ, thời gian sinh, Zipformer nghe lại — §7.8
    │                 ├ notifications.md                          # số dòng trước và sau đổi lược đồ, thời gian
    │                 │                                           #   chốt kỳ, đối soát — §9.21.4
    │                 └ {antispoof,detection,recognition,rppg}/   # số theo nhánh; rppg: vì sao không dùng (§3)
    └── thesis/                                  # bản báo cáo ĐATN
        ├── slide/Slide_bao_ve.pptx              # slide bảo vệ trên mẫu PowerPoint của trường, sửa thẳng bằng PowerPoint;
        │                                        #   số và hình lấy từ quyển, sửa quyển thì sửa theo
        └── latex/                               # nguồn LaTeX của quyển, PDF dựng ở build/ ❌ gitignore
            └── Hinhve/                          # ảnh chụp, ảnh màn hình, sơ đồ
                └── drawio/                      # nguồn duy nhất của mọi sơ đồ: <nhãn>.drawio cho \label{fig:<nhãn>},
                                                 #   cạnh nó <nhãn>.pdf do make thesis-figs xuất, commit để quyển
                                                 #   dựng được ở máy không có draw.io
```

| File gốc | Vai trò |
|---|---|
| `.editorconfig` | Thống nhất indent/EOL cho 4 ngôn ngữ. Không có thì diff đầy nhiễu whitespace |
| `.gitattributes` | `* text=auto eol=lf`, `*.tflite binary`, `*.espdl binary`, `**/generated/** linguist-generated` |
| `.pre-commit-config.yaml` | Chạy `check_comments` · `ruff` · `clang-format` · `prettier` trước khi commit, và `check_commit_msg` lúc viết commit message: khuôn của CLAUDE.md §5, không tiếng Việt, không trailer AI. `make setup` cài hook `commit-msg` |
| `ruff.toml` | Một kiểu Python cho cả repo: `extend = "ml/pyproject.toml"`, nên `tools/`, `hardware/gen/` và các `pytest_*.py` của test app firmware lint và format theo đúng 100 cột và bộ luật của `ml/`; file trong `ml/` vẫn đọc `ml/pyproject.toml` vì ruff lấy cấu hình gần nhất. `make lint` và job `contracts` chạy ruff từ gốc, bằng đúng phiên bản `ml/uv.lock` khoá |
| `Makefile` | Điểm vào duy nhất, và là Makefile duy nhất của repo: mọi lệnh của sáu khối — cài môi trường, sinh code, kiểm tra, dữ liệu, train, lượng tử, xuất model, firmware, gắn board vào WSL qua usbipd, backend, frontend, deploy. `make help` liệt kê; lệnh chưa có target thì thêm target rồi mới chạy |

Ba khối `ml` / `firmware` / `backend+frontend` **không bao giờ copy định nghĩa của nhau**. Payload MQTT, danh sách model đang deploy, vector kiểm thử — tất cả nằm ở `contracts/`, mỗi bên sinh code từ đó. Đây là thứ giữ monorepo không rữa sau vài tháng.

**`hardware/` commit cái gì.** File KiCad là source dạng s-expression nên vào git và diff được.
PDF datasheet thì không: bản quyền thuộc nhà sản xuất, mà git không bao giờ quên một blob đã trót
commit. Thay vào đó `datasheets/INDEX.md` giữ **danh tính** của từng file — tên file ↔ URL ở §2.6 ↔
sha256 — đúng khuôn `contracts/models.lock.json` giữ sha256 còn `.tflite` thì gitignore. Sơ đồ module
kéo từ hãng đi theo luật `third_party/` (CLAUDE.md §2.10): không sửa, ghi nguồn vào `vendor/UPSTREAM.md`.

**Sơ đồ nguyên lý là ảnh chụp của §2, không phải nguồn thứ ba.** Chân GPIO vẫn khai ở đúng hai chỗ —
`app_config.h` và §2 (CLAUDE.md §1.3). Mỗi bản trong `export/` đóng dấu git sha của §2 lúc vẽ; lệch
nhau thì **§2 đúng**, sơ đồ vẽ lại, không bao giờ ngược lại.

**`hardware/gen/` là nguồn, `hardware/kicad/` là sản phẩm.** Ba script sinh ra toàn bộ file KiCad
từ bảng chân của §2: `gen_sch.py` → sơ đồ + thư viện symbol, `gen_pcb.py` → PCB, `gen_fp.py` →
footprint devkit tự vẽ. Bảng dữ liệu trong `gen_sch.py` chép thứ tự chân từng module theo §2.3, nên
sửa một chân là sửa ở §2 trước, rồi ở script, rồi sinh lại — không bao giờ sửa tay file `.kicad_*`.
File sinh ra **vẫn commit** (chúng là thứ mở được bằng KiCad và là thứ đem đi đặt in), nhưng sửa tay
chúng thì lần sinh sau mất sạch. Sinh lại phải **cho ra file y hệt**: uuid đặt theo tên linh kiện
chứ không lấy ngẫu nhiên, nếu không mỗi lần chạy là diff hai nghìn dòng và không ai soát được gì.

### 4.2 `contracts/` — nguồn sự thật duy nhất

```
contracts/
├── schema/                              # JSON Schema — viết 1 lần, sinh ra 3 ngôn ngữ
│   ├── attendance_record.schema.json
│   ├── heartbeat.schema.json
│   ├── device_event.schema.json
│   ├── device_cmd.schema.json
│   ├── enroll_payload.schema.json
│   └── ota_manifest.schema.json
├── mqtt_topics.yaml                     # topic + QoS + retained + chiều + schema tương ứng
├── golden/                              # ✅ COMMIT — vector vàng: Python sinh, C kiểm
│   ├── detection/{decode/, nms/}         #   case_000.gold, case_001.gold, ... trong mỗi thư mục
│   ├── antispoof/{preproc/}
│   └── recognition/{align/, l2norm/, cosine/}
├── models.lock.json                     # model đang deploy: file, sha256, run_id, arena_bytes, threshold_permille
└── README.md
```

`tools/gen_contracts.py` sinh ra:

| Nguồn | File sinh ra | Ai dùng |
|---|---|---|
| `contracts/schema/` | `backend/src/common/generated/*.ts` | DTO + validation của NestJS |
| `contracts/schema/` | `frontend/types/generated/*.ts` | React |
| `contracts/schema/` | `firmware/components/common/include/gen_payload.h` | struct + hàm serialize/parse |
| `contracts/mqtt_topics.yaml` | `firmware/components/common/include/gen_topics.h` | `net_mqtt` dựng topic, QoS, retained |
| `contracts/mqtt_topics.yaml` | `backend/src/common/generated/topics.ts` | module `mqtt` của NestJS (E11-T4) |

**Một điểm vào duy nhất, không phải hai script.** Hai nguồn trong `contracts/` nuôi năm đích,
nhưng CI chỉ gọi **một** lệnh rồi `git diff --exit-code`. Tách thành hai script là đẻ ra chỗ
thứ hai có thể quên, mà triệu chứng của việc quên là code sinh ra lệch âm thầm — đúng thứ
`.github/workflows/contracts.yml` sinh ra để chặn. Generator chia module bên trong theo nguồn, không chia theo
file thực thi.

**Frontend không nhận bảng topic.** Nó lấy dữ liệu qua REST và WebSocket của `api` chứ không nối
thẳng vào broker (§4.7), nên phát `topics.ts` sang đó là phát một hợp đồng mà không ai bên ấy
dùng — và một hợp đồng không ai dùng là một hợp đồng không ai phát hiện ra lúc nó sai.

**Topic dựng bằng hàm, không bằng chuỗi định dạng.** `gen_topics.h` phát mỗi topic một hàm nhận
buffer của người gọi cộng một macro chốt độ dài tối đa, thay vì phát hằng `"kiosk/%s/up/..."`
để nơi gọi tự `snprintf`. Chuỗi định dạng đẩy việc canh buffer ra từng nơi gọi, nên tràn là lỗi
lúc chạy; hàm với macro độ dài biến nó thành lỗi lúc biên dịch.

**File sinh ra không được sửa tay.** CI chạy lại generator rồi `git diff --exit-code` — lệch là fail.

`golden/` giải bài toán "hậu xử lý Python phải khớp 1:1 với C": mỗi nhánh có `postproc/emit_golden.py` xuất tensor đầu vào cộng kết quả mong đợi, `firmware/test_apps/parity` đọc **chính file đó** và so sánh trên board. Lệch ở decode anchor / NMS / affine warp lộ ra ngay, không phải mò lúc tích hợp.

**Định dạng là `.gold`, một khối nhị phân phẳng little-endian, không phải `.npz`.** `.npz` là file zip: đọc nó trên MCU cần một trình phân tích zip cộng npy dài hơn chính phép kiểm, mà không kiểm thêm được gì. Khuôn: magic `GOLD`, `version` u32, `count` u32, rồi mỗi tensor một bản ghi — tên 32 B nul-đệm, `dtype` u32 (0 `f32`, 1 `i8`, 2 `i32`, 3 `u8`, 4 `u16` — khung camera là RGB565), `ndim` u32, `dims` 4×u32, `nbytes` u32, dữ liệu đệm lên bội 4 B. `ml/src/facepipe/export/emit_golden.py` giữ **đúng khuôn này** — hàm ghi và hàm đọc — còn ba `postproc/emit_golden.py` chỉ dựng ca kiểm của nhánh mình; một khuôn một chỗ, ba nhánh vẫn độc lập theo §4.5.

`test_apps/parity` nướng cả cây `contracts/golden/` vào partition `storage` bằng `littlefs_create_partition_image(... FLASH_IN_PROJECT)`, nên board mở chúng qua `/lfs` như file thường và không cần đường truyền riêng nào.

`models.lock.json` (bộ ESP-DL đang deploy; `arena_bytes` chỉ khác 0 với một `.tflite` của TFLM, §3.8):
```json
{
  "detection":   { "file": "yunet_s8.espdl",         "sha256": "6832...", "run_id": "detection/20260831-1616_cc931df_36fbea",   "arena_bytes": 0, "threshold_permille": 350 },
  "antispoof":   { "file": "minifasnet_s8.espdl",    "sha256": "ed94...", "run_id": "antispoof/20260918-0118_c1d09c8_5d7b35",   "arena_bytes": 0, "threshold_permille": 500 },
  "recognition": { "file": "mobilefacenet_s8.espdl", "sha256": "5af1...", "run_id": "recognition/20260923-2106_59828c4_9a6954", "arena_bytes": 0, "threshold_permille": 450 }
}
```

### 4.3 Quy ước áp dụng cho cả repo

| Loại | Ví dụ | Git |
|---|---|---|
| Source | code, config YAML, schema, file split `.txt`, asset gốc (font, WAV, icon) | ✅ commit |
| Sinh từ `contracts/` | `*/generated/*`, `gen_payload.h`, `gen_topics.h` | ✅ commit — không sửa tay, CI sinh lại rồi `git diff --exit-code` |
| Sinh ra từ source, sinh lại được tại chỗ | `sdkconfig`, `managed_components/`, `build/` | ❌ gitignore |
| Artifact nặng | checkpoint, `.onnx`, `.tflite`, ảnh dataset | ❌ gitignore — lưu ngoài (NAS/S3), ghi sha256 vào lock file |
| Dữ liệu thô | dataset tải về | ❌ gitignore — mô tả trong `manifest.yaml` |
| Cấu hình công cụ AI agent | `CLAUDE.md`, `.claude/`, `.cursor/` | ❌ gitignore — chỉ tồn tại ở máy local |

Bốn thứ **bắt buộc commit** dù là dữ liệu hoặc code sinh tự động: `contracts/golden/` (~1,2 MB), `ml/data/splits/`, `contracts/models.lock.json`, và toàn bộ code sinh từ `contracts/`. Mất chúng là mất khả năng tái lập, hoặc mất chốt chặn giữ ba khối khớp nhau.

---

### 4.4 `ml/` — Python

#### 4.4.1 Tách dữ liệu ra khỏi code

Dataset hàng trăm GB không nằm trong repo. `ml/data/` là **thư mục dữ liệu**, gitignore toàn bộ trừ `README.md`, `splits/`, `**/manifest.yaml`. Đường dẫn thật khai trong `configs/common/paths.yaml`, có thể symlink sang ổ khác.

**Ba tầng dữ liệu — không bao giờ trộn:**

| Tầng | Nội dung | Quy tắc bất di bất dịch |
|---|---|---|
| `raw/` | Đúng như lúc tải về | **Read-only.** Không script nào được ghi vào đây |
| `interim/` | Đã giải nén / đổi định dạng (`.rec` → shard jpg, WIDER → COCO json) | Sinh lại được từ `raw/` bằng 1 lệnh |
| `processed/` | Để trống: ba nhánh nạp thẳng shard ở `interim/`, crop và căn mặt đã nằm sẵn trong shard | — |

Nếu một thư mục không sinh lại được bằng script thì nó đang nằm sai tầng.

**Hai ổ — quyết định bằng việc tập dữ liệu có vừa page cache hay không**

Ba tầng ở trên chia theo *vòng đời*. Chỗ đặt file là chuyện khác hẳn, và nó chỉ có một
câu hỏi: **tập dữ liệu có vừa page cache không?** Ổ khai ở `paths.yaml`:

| Khoá | Đường dẫn | Dành cho |
|---|---|---|
| `cold_drive` | `/mnt/e/face-attendance-data` — ổ Windows qua **drvfs** | Bản tải về, và mọi tập **lớn hơn page cache** |
| `fast_drive` | `/data/face-attendance` — ảnh **ext4** đặt trên chính ổ đó | Tập **nhỏ hơn page cache** mà vòng train đọc lại mỗi epoch |

`fast_drive` là một file `E:\wsl-data.img` được `mount -o loop` vào `/data`, khai trong
`/etc/fstab` để còn sống sau `wsl --shutdown`. Dữ liệu vẫn nằm vật lý trên `E:`; khác biệt
là WSL đọc nó bằng ext4 native thay vì qua giao thức drvfs.

Số đo trên máy này, cùng một tập ảnh, cùng vòng đọc:

| Cách đọc | drvfs | ext4 loop |
|---|---|---|
| File nhỏ (~115 KB), cache **lạnh** | 90,8 ảnh/s | 141,8 ảnh/s |
| File nhỏ (~115 KB), cache **nóng** | 255 ảnh/s | **38.856 ảnh/s** |
| File lớn, đọc tuần tự | **197 MB/s** | 33 MB/s |

Hai đường này **cắt nhau**, nên không có ổ nào thắng tuyệt đối:

- **drvfs không được page cache của Linux giữ.** Đọc lại tập cũ vẫn phải qua Windows,
  mỗi epoch, mãi mãi — 255 ảnh/s là trần. File trên ext4 thì được giữ như file thường,
  nên từ epoch 2 trở đi gần như miễn phí: nhanh hơn **152×**.
- **ext4 trên loopback có trần băng thông ~33 MB/s**, vì mọi block của nó vẫn phải đi qua
  drvfs. Nâng readahead của loop device từ 128 KB lên 4 MB **không đổi gì** — đã thử.
- drvfs đắt ở **số lần mở file** (~15 ms mỗi lần), không ở số byte.

Nên: tập vừa cache thì ext4 thắng áp đảo nhờ được cache; tập không vừa cache thì đằng nào
cũng phải đọc lại từ đĩa mỗi epoch, và lúc đó drvfs thắng nhờ băng thông gấp 6 lần.

**Trần cache là con số phải tính, không được đoán.** WSL được cấp 10 GB, tiến trình train
chiếm ~2,5 GB, nên phần còn lại cho page cache là **~7 GB**.

**Symlink không cứu được gì.** Một symlink đặt trên drvfs trỏ sang ext4 vẫn bắt mỗi lần
`open()` trả tiền tra cứu drvfs trước. Muốn drvfs ra khỏi vòng lặp thì **cả mục lục lẫn
payload** phải nằm trên `fast_drive`.

**Luật xếp dữ liệu**

| Nhánh | Đọc mỗi epoch | Cỡ tập | Dạng đúng | Ổ |
|---|---|---|---|---|
| Detection | 11.618 ảnh | **1,4 GB** | file lẻ, **ảnh gốc** WIDER_train | `fast_drive` |
| Anti-spoof | **419.935 mặt × 2 tỉ lệ** | 8,2 GB | **shard**, hai tỉ lệ **cùng một record** | `cold_drive` |
| Recognition | 5.179.510 ảnh | 36 GB | shard — mirror đã sẵn dạng này | `cold_drive` |

**Student detection dùng file lẻ chứ không shard, và đó là ngoại lệ có lý do.** Luật shard ở
trên tồn tại để né phí mở file 15 ms của drvfs; `fast_drive` đã xoá phí đó (cache nóng cho
38.856 ảnh/s). Với 11.618 ảnh nằm gọn trong page cache thì shard không mua thêm gì, mà lại
đổi `Dataset` lấy `IterableDataset` — mất trộn mẫu ở mức từng ảnh, chỉ còn trộn theo bộ đệm.

**Student detection đọc ảnh gốc, dù nghẽn của nhánh này là giải nén chứ không phải mở
file.** Số đo:

| | ảnh/s (chỉ đọc) | ảnh/s (đọc + train) | epoch |
|---|---|---|---|
| Ảnh gốc 1,4 GB | 258 | 271 | 28 s |
| Thu nhỏ cạnh dài 320, 394 MB | 1.135 | 1.111 | 10 s |

Bản thu nhỏ nhanh hơn nhưng sai với công thức của student: §3 Lớp 2 đưa `crop_scale`
`[0.3, 1.0]` vào. Cắt 30% của bản 320 px rồi đưa về 160 px là **phóng 1,67×**, tức bịa
pixel; cắt 30% của ảnh gốc 1024 px cho 307 px rồi thu về 160 px là chi tiết thật. Cái giá
đo được là epoch 28 giây so với 19.

Mọi run của cùng một nhánh phải đọc **cùng một** tập ảnh, nếu không thì hai run không so được với nhau.

Detection là nhánh **duy nhất** đọc file lẻ (lý do ở trên); may là nó cũng là nhánh duy
nhất đủ nhỏ để nằm trọn trong page cache. Hai nhánh còn lại vượt xa
trần 7 GB nên đặt trên `fast_drive` chỉ đổi băng thông 197 MB/s lấy 33 MB/s: recognition
sẽ mất **18,6 phút mỗi epoch** thay vì **3,1 phút**, đổi lại không được gì.

Ở 150 file/s, riêng việc mở file của anti-spoof đã tốn **~93 phút mỗi epoch**, trong khi
model 0,53M tham số tính xong trong vài giây. Đóng gói thành shard là chênh lệch giữa
nhánh đó mất mười ngày hay một ngày. Gói hai tỉ lệ vào một record thì một epoch trả tiền
419.935 lần đọc chứ không phải 839.870.

Record trong shard gom theo **dấu chấm đầu tiên** của tên member — đúng quy ước
WebDataset mà shard MS1MV3 đang dùng (`{key}.jpg` + `{key}.cls`). Đó là thứ cho phép một
record chở nhiều payload: `{key}.tight.jpg` + `{key}.wide.jpg` + `{key}.json`.

**Resize sẵn chỉ khi vô hại.** Ảnh trong shard được resize về đúng kích thước train *chỉ
khi* pipeline train không có augment phóng to — nếu có, resize là âm thầm bớt thông tin
model đáng lẽ được thấy. Nhánh detect có scale augment, nên **giữ ảnh
gốc**.

> **Tối ưu cách xếp, không tối ưu giao thức.** Được phép đổi: bố cục file, số worker,
> kích thước shard, thứ tự đọc. **Không được đổi để chạy nhanh hơn**: split (§1.3),
> điều kiện so sánh của bảng đối chứng (§3.7), tập calib tách khỏi test, hay việc đo
> accuracy sau INT8 trên `test_device`. Nhanh mà mất một trong số đó là hỏng cả kết quả.

#### 4.4.2 Chia theo bài toán trước, theo dataset sau

```
ml/data/                                      # gitignore, trừ 3 loại file đánh ✅
├── README.md                                 # ✅ cái gì phải nằm ở đâu, lệnh nào sinh ra
│
├── raw/
│   ├── detection/
│   │   ├── widerface/
│   │   │   ├── {WIDER_train, WIDER_val, WIDER_test, wider_face_split}/
│   │   │   │                                 #   WIDER_train nằm trên fast_drive: student đọc lại
│   │   │   │                                 #   ảnh gốc mỗi epoch (§4.4.1)
│   │   │   ├── eval_tools/ground_truth/      # ★ Easy/Medium/Hard — thang do cua muc 0.80
│   │   │   └── manifest.yaml                 # ✅
│   │   └── retinaface_labels/
│   │       ├── {train, val, test}/label.txt
│   │       └── manifest.yaml                 # ✅
│   ├── antispoof/
│   │   ├── celeba_spoof/                     # parquet, mirror Ar4ikov
│   │   │   ├── data/*.parquet
│   │   │   └── manifest.yaml                 # ✅
│   │   └── xdomain/                          # ★ test khác miền, thay 4 bộ phải ký giấy
│   │       ├── nuaa/          + manifest.yaml    # ✅ ảnh in
│   │       ├── unique_live/   + manifest.yaml    # ✅ live đối chứng
│   │       ├── unique_replay/ + manifest.yaml    # ✅ màn hình phát lại
│   │       ├── axon_masks/    + manifest.yaml    # ✅ video, mặt nạ latex 3D
│   │       ├── lcc_fasd/      + manifest.yaml    # ✅ training · development · evaluation
│   │       └── synthaspoof/   + manifest.yaml    # ✅ ảnh tổng hợp, train · test
│   ├── recognition/
│   │   ├── ms1mv3/{train.rec, train.idx, property}     + manifest.yaml   # ✅ mặc định
│   │   ├── glint360k/glint360k-*.tar.gz                + manifest.yaml   # ✅ webdataset sẵn
│   │   ├── benchmarks/{lfw/, ...}                      + manifest.yaml   # ✅
│   │   └── lfw_pairs/pairs.txt                         + manifest.yaml   # ✅ tên người của lfw.bin
│   └── device/                               # ★ ảnh OV5640 tự thu — dùng cho CẢ 3 nhánh
│       └── ov5640/
│           ├── images/                       # <session>_<seq>.jpg, gốc từ board
│           ├── meta/                         # <session>_<seq>.json: lux, khoảng cách, phơi sáng
│           └── manifest.csv                  # ✅ file, person_id, session, lighting,
│                                             #    distance_cm, is_spoof, spoof_type, capture_date
│
├── interim/                                  # trên cold_drive (§4.4.1)
│   ├── detection/widerface_coco/{train.json, val.json}      # box + 5 landmark, format COCO
│   ├── antispoof/celeba_spoof_crops/{train, valid, test}/shard_*.tar
│   │                                             #   1 record = tight.jpg + wide.jpg + json
│   │                                             #   ★ hop mat cat bang nhanh detect,
│   │                                             #     KHONG dung cot Bbox cua dataset (§3)
│   ├── antispoof/xdomain/<bộ>/[<phần>/]shard_*.tar   # các bộ khác miền, cùng khuôn record;
│   │                                             #   mặt cũng do nhánh detect cắt (xdomain_crop.py)
│   ├── recognition/ms1mv3_shards/{000000.tar, ...}          # webdataset
│   │   └── record_counts.json                # ★ so ban ghi moi split giu lai, sinh tu dong
│   │                                         #   lan dau. Dem tay phai doc het 36 GB, va
│   │                                         #   lich LR can con so do TRUOC khi train
│   └── recognition/identities.txt                           # danh sach ID doc tu shard
│
├── processed/                                # trống: ba nhánh nạp thẳng từ interim/, crop và
│                                             #   căn mặt đã nằm sẵn trong shard
│
├── splits/                                   # ✅ COMMIT TOÀN BỘ
│   ├── detection/v1/{train.txt, landmark_val.txt, SPLIT.md}
│   │                                             #   val cua WIDER dung truc tiep de do AP,
│   │                                             #   khong can file split
│   ├── antispoof/v1_upstream/{train_ids.txt, val_ids.txt, test_ids.txt, SPLIT.md}   # phần CelebA-Spoof, không đổi
│   ├── antispoof/v2_upstream_lcc_synth/{lcc_{train,val,test}_ids.txt, synth_{train,test}_ids.txt, SPLIT.md}
│   │                                             #   hai bộ trộn thêm từ 11/09 (§1.2); tên ảnh chọn đúng luật của xdomain_crop.py
│   ├── recognition/v1_identity_disjoint/{train_ids.txt, val_ids.txt, SPLIT.md}
│   └── device/v1/{test_device.txt, SPLIT.md}   # calib_{det,spoof,recog}.txt khi đủ ảnh (E3-T7)
│
└── cache/                                    # LMDB/npy cache của DataLoader — xoá lúc nào cũng được
```

**`manifest.yaml`** — mỗi dataset một file. Đây chính là thứ để "lần sau lục lại":
```yaml
name: widerface
source_url: http://shuoyang1213.me/WIDERFACE/
downloaded: 2026-09-02
license: research-only
sha256:
  WIDER_train.zip: 3fedf70df8c1a2...
counts: { images: 32203, faces: 393703 }
notes: dùng annotation 5 landmark của RetinaFace, KHÔNG dùng label box gốc
consumed_by: [detection]
```

**`SPLIT.md`** — mỗi split một file:
```
Quy tắc:  identity-disjoint, seed=42, tỉ lệ 80/10/10 theo person_id
Sinh bằng: python -m facepipe.data.make_split --task recognition --seed 42
sha256:   train_ids.txt = a3f9c1...  val_ids.txt = 77b204...
Số ID:    train 288186 / val 36023 / test 36023
```

`calib_*.txt` và `test_device.txt` **phải có test tự động kiểm tra không giao nhau** (`ml/tests/test_splits.py`). Đây là loại lỗi im lặng làm kết quả INT8 đẹp giả — calibrate trên chính ảnh dùng để test thì con số nào cũng đẹp.

#### 4.4.3 Code

```
ml/
├── pyproject.toml  ├── uv.lock            # ✅ pin phiên bản, không dùng requirements.txt rời
├── Dockerfile                             # môi trường train tái lập được
├── .env.example                           # ✅ commit — HF_TOKEN và các biến, giá trị giả
├── .env                                   # ❌ gitignore — giá trị thật (§4.9)
│
├── configs/
│   ├── common/{paths.yaml,
│   │           quant.yaml}                # thang ESP-DL: mặc định, hàng timing, khối mỗi nhánh (§3.7)
│   ├── detection/yunet.yaml
│   ├── antispoof/{minifasnet.yaml, minifasnet_v2.yaml, minifasnet_distill.yaml}  # v2: trọng số nhập; distill: student w32 (ADR-0003)
│   └── recognition/{mobilefacenet.yaml, mobilefacenet_eca.yaml}  # eca: trọng số nhập FRBench, chạy ESP-DL
│
├── src/facepipe/
│   ├── core/                              # ── HẠ TẦNG TRAIN: 3 nhánh cùng import ──
│   │   │   KHÔNG chứa tên nhánh nào. Không import ngược từ tasks/.
│   │   ├── registry.py                    # @register("yunet") → gọi model bằng tên trong YAML
│   │   ├── config.py                      # pydantic schema + merge YAML + override CLI
│   │   │                                  #   ★ load_run_config() doc lai config da dong
│   │   │                                  #     bang cua mot run cu: run la bat bien nen
│   │   │                                  #     no co the chua muc ma schema da bo
│   │   ├── trainer.py                     # vòng train chung: AMP, EMA, grad-clip, ckpt, resume
│   │   ├── run_dir.py                     # ★ tạo thư mục run, ghi config.resolved + env + split.lock
│   │   ├── scheduler.py  ├── metrics.py  ├── logger.py  └── seed.py
│   │
│   ├── data/                              # dataset của từng nhánh nằm ở tasks/<nhánh>/data.py
│   │   ├── transforms/sensor_sim.py
│   │   ├── prepare/                       # ★ raw → interim → processed
│   │   │   ├── widerface_to_coco.py
│   │   │   ├── celeba_spoof_parquet.py    # mirror CelebA-Spoof là parquet, không phải bbox.json
│   │   │   │                              #   ra thẳng shard, hai tỉ lệ trong một record
│   │   │   ├── recordio_to_wds.py         # MXNet RecordIO → shard; Glint360K đã shard sẵn
│   │   │   ├── images_to_wds.py           # ★ NƠI DUY NHẤT định nghĩa bố cục record shard
│   │   │   │                              #   ShardWriter, read_shard, phần shard của từng worker
│   │   │   │                              #   — dùng cho cả 3 nhánh
│   │   │   ├── xdomain_crop.py            # bốn bộ khác miền → shard, mặt do nhánh detect tìm
│   │   │   │                              #   crop mà kiosk không tự tạo ra được thì không phải phép thử công bằng
│   │   │   └── device_index.py            # quét ov5640/images → manifest.csv
│   │   └── make_split.py                  # ★ sinh split + ghi SPLIT.md + sha256
│   │
│   ├── tasks/                             # ── BA NHÁNH, MỖI NHÁNH MỘT THƯ MỤC ĐỘC LẬP ──
│   │   │   Cùng khuôn: model/ · losses/ · postproc/ · data.py · quant.py · train.py · eval.py
│   │   │   Kiến trúc, metric, số đo của nhánh nằm ở §1, §3 và docs/measurements/<nhánh>/
│   │   │   ★ = file phải khớp 1:1 với bản C ở firmware, kiểm bằng contracts/golden/
│   │   │
│   │   ├── detection/
│   │   │   ├── model/
│   │   │   │   ├── yunet.py               # backbone + neck
│   │   │   │   ├── head.py                # 3 đầu ra: cls / bbox / 5 landmark
│   │   │   │   ├── anchors.py             # ★ sinh prior box, khớp anchors trong decode.cpp
│   │   │   │   └── blocks.py              # conv-bn-relu6, depthwise sep, kênh bội 8
│   │   │   ├── losses/
│   │   │   │   └── task_loss.py           # focal + IoU + landmark L1 trên nhãn thật
│   │   │   ├── postproc/
│   │   │   │   ├── decode.py              # ★ ai_engine/src/detection/decode.cpp
│   │   │   │   ├── nms.py                 # ★ ai_engine/src/detection/nms.cpp
│   │   │   │   └── emit_golden.py         # → contracts/golden/detection/{decode,nms}/
│   │   │   ├── data.py                    # dataloader + augment riêng nhánh
│   │   │   ├── quant.py                   # móc của thang ESP-DL: calib, khung dò, thước (§3.7)
│   │   │   ├── train.py                   # điểm vào duy nhất để train nhánh này
│   │   │   └── eval.py                    # WIDER AP + NMSE landmark trên ảnh OV5640
│   │   │
│   │   ├── antispoof/
│   │   │   ├── model/
│   │   │   │   ├── minifasnet_v2_se.py
│   │   │   │   ├── minifasnet_v2.py           # ★ MiniFASNetV2 upstream, tên thuộc tính giữ nguyên để
│   │   │   │   │                              #   nạp thẳng state_dict; kích hoạt là cờ (§3)
│   │   │   │   └── blocks.py              # ConvBnAct(relu); SE gate HardSigmoid ReLU6(x+3)/6
│   │   │   ├── losses/
│   │   │   │   ├── task_loss.py           # CE live/spoof trên nhãn; SpoofBatch
│   │   │   │   └── distill_loss.py        # ★ KL·T² tới logit teacher, không nhãn (ADR-0003)
│   │   │   ├── postproc/
│   │   │   │   ├── preproc.py             # ★ ai_engine/src/antispoof/preproc.cpp
│   │   │   │   └── emit_golden.py         # → contracts/golden/antispoof/preproc/
│   │   │   ├── data.py                    # patch crop 1.0×/2.7×, augment in ảnh + màn hình
│   │   │   ├── quant.py
│   │   │   ├── train.py
│   │   │   ├── import_minifasnet.py       # ★ .pth upstream → run đúng cấu trúc §4.2, gấp BGR/255/lớp vào
│   │   │   │                              #   trọng số, kiểm parity với ONNX gốc trước khi ghi (§3)
│   │   │   └── eval.py                    # ACER, HTER cross-dataset, ROC tập tự thu
│   │   │
│   │   └── recognition/
│   │       ├── model/
│   │       │   ├── mobilefacenet.py
│   │       │   ├── mobilefacenet_eca.py   # ★ kiến trúc FRBench, tên thuộc tính giữ nguyên để nạp
│   │       │   │                          #   thẳng state_dict; ECA nhân broadcast, không Expand (§3)
│   │       │   └── blocks.py              # ConvBnAct(relu), giữ CLE 48/48 cặp conv
│   │       ├── losses/
│   │       │   └── arcface.py             # margin loss trên nhãn thật
│   │       ├── postproc/
│   │       │   ├── align.py               # ★ ai_engine/src/recognition/align.cpp
│   │       │   ├── l2norm.py              # ★ ai_engine/src/recognition/l2norm.cpp
│   │       │   ├── cosine.py              # ★ svc_facedb/src/embedding_index.cpp
│   │       │   └── emit_golden.py         # → contracts/golden/recognition/{align,l2norm,cosine}/
│   │       ├── data.py                    # webdataset Glint360K + sampler theo ID
│   │       ├── quant.py
│   │       ├── train.py
│   │       ├── import_frbench.py          # ★ .pth FRBench → run đúng cấu trúc §4.2, kiểm parity (§3)
│   │       └── eval.py                    # LFW/CFP-FP/AgeDB + TAR@FAR tập nhân viên
│   │
│   ├── compress/
│   │   └── quant/
│   │       ├── {fold_bn.py, cle.py, bias_correction.py, ptq_tflite.py}   # Q1 của TFLM
│   │       ├── ptq_espdl.py                # bậc 1–2: ESP-PPQ, kiểm ONNX, Simulator, same_integers (§3.7)
│   │       ├── mixed_espdl.py              # bậc 3: lớp nhạy nhất lên int16 theo SNR từng lớp
│   │       ├── qat_espdl.py                # bậc 4: QAT trên đồ thị int8, số mũ giữ nguyên
│   │       ├── export_espdl.py             # .espdl + mẫu thử khung thật, chặn phép thụ động đổi số mũ
│   │       ├── espdl_shapes.py             # phát lại get_output_shape của esp-dl trên .info
│   │       ├── esp_ppq_patches.py          # bản vá ESP-PPQ theo nhánh, mỗi bản một test ghim
│   │       ├── espdl_profile.py            # bảng profile của esp-dl → giờ theo op, PSRAM, nhãn đường chậm
│   │       ├── ladder.py                   # các bậc, <run>/int8/ladder.yaml, đồ thị từng hàng
│   │       └── probe.py                    # bản dò: đồ thị + bản cắt + khung thật cho test_apps/probe
│   │
│   └── export/
│       ├── to_onnx.py  ├── onnx_to_tf.py  ├── tf_to_tflite_int8.py
│       ├── tflite_op_check.py             # đối chiếu op ↔ danh sách ESP-NN/TFLM
│       ├── espdl_op_check.py              # đối chiếu op ↔ module ESP-DL đăng ký (§3 lớp 1)
│       ├── emit_golden.py                 # ★ khuôn .gold: hàm ghi và hàm đọc, ba nhánh dùng chung
│       ├── pack_models_partition.py       # gộp 3 file của một runtime + header → models.bin
│       └── update_lock.py                 # ★ ghi contracts/models.lock.json
│
├── bench/{host_bench.py,                  # ★ chấm onnx | tflite | espdl, ba nhánh, cùng metric với torch
│          runtime_report.py,              # ★ bảng ba runtime: chấm trên máy, đọc log bench_ai → runtime_compare.md
│          device_client.py,
│          live_demo.py,                   # ★ detect → align → spoof → recog, webcam host
│          cam_bridge.py}                  # ★ chạy trên Windows: virtual cam → MJPEG
│       ★ Điểm vào chạy thẳng, KHÔNG phải thư viện. Nằm ngoài src/facepipe/ vì gói cài
│         đặt được không được kéo theo cv2 và http.server của một cái demo.
│         cv2 khai ở extra `bench` của pyproject; `make ml-sync` cài nó cùng các extra khác.
│
├── scripts/                               # đánh số = thứ tự chạy
│   ├── _resume_loop.sh                    # ★ khong danh so vi khong chay truc tiep:
│   │                                      #   ham dung chung, moi script train source no.
│   │                                      #   Train chet thi tu chay lai tu last.pth cua
│   │                                      #   chinh no, co tran so lan de khong lap vo han
│   ├── 00_fetch_raw.sh          ├── 01_prepare_interim.sh   ├── 02_make_splits.sh
│   │                            #   ★ 01 nhanh antispoof can checkpoint detection
│   │                            #     da train: cat mat bang detect, khong bang Bbox (§3)
│   ├── 20_train_det.sh ├── 21_train_spoof.sh ├── 22_train_recog.sh
│   ├── 30_quantize.sh
│   ├── 50_pack_and_flash.sh     # xuất model và golden là module Python, gọi qua
│   │                            #   `make export` và `make golden`
│   └── trainctl.sh              # ★ start | pause | resume | check cho mot nhanh.
│                                #   Khong phai mot chang cua pipeline nen khong
│                                #   co so, giong _resume_loop.sh
│
├── artifacts/                             # ❌ gitignore
│   │   ★ TRỤC PHÂN CHIA CẤP 1 LÀ NHÁNH MODEL, giống configs/ · data/ · tasks/
│   ├── detection/
│   │   ├── runs/<YYYYMMDD-HHMM>_<gitsha7>_<cfghash6>/     # mỗi lần train = 1 thư mục bất biến
│   │   │   ├── config.resolved.yaml       # config đã merge, không phải file gốc
│   │   │   ├── split.lock                 # sha256 của split đã dùng
│   │   │   ├── env.txt                    # uv pip freeze + CUDA + GPU + commit
│   │   │   ├── ckpt/{best.pth, last.pth}
│   │   │   ├── metrics.json
│   │   │   ├── int8/                      # thang ESP-DL của run (§3.7), sinh lại được
│   │   │   │   ├── ladder.yaml            # mỗi hàng: bậc, thước của nhánh, Δ so với Q0
│   │   │   │   └── <hàng>/{graph.native, <nhánh>.espdl, .info, .json, probe/}
│   │   │   └── tb/
│   │   ├── onnx/{model_fp32.onnx, model_qdq.onnx}
│   │   ├── tf/<tên>/                      # SavedModel, chặng giữa onnx2tf → TFLiteConverter
│   │   │                                  # ↑ sinh lại được, giữ để đổi cấu hình quantize
│   │   │                                  #   mà không phải chạy lại onnx2tf
│   │   ├── tflite/{yunet_fp32.tflite, yunet_int8.tflite}
│   │   ├── espdl/{yunet_s8.espdl, .info, .json}   # ESP-PPQ ghi kèm .info (shape, exponent) và .json
│   │   └── reports/op_check.txt
│   │                                      # ↑ sinh lại được. Số đo giữ lại: docs/measurements/
│   │      Tên trên là của **một** model đã chốt. Khi đang so nhiều checkpoint thì gắn
│   │      thêm hậu tố giờ của run: `model_fp32_0944.onnx`, `minifasnet_int8_0944.tflite`.
│   ├── antispoof/                         # ↑ y hệt khuôn trên
│   ├── recognition/                       # ↑ y hệt khuôn trên
│   └── device/                            # kết quả đo trên board, dùng chung 3 nhánh
│       ├── <YYYYMMDD>_<fwsha7>/{arena.csv, latency_per_op.csv, accuracy.json}
│       └── locks/                         # lock thí nghiệm nhiều nhánh (§6.2.2): bộ TFLM đối chứng,
│                                          #   bộ ESP-DL cùng model; nội dung chép vào latency.md §13
│
├── notebooks/                             # ❌ gitignore output, ✅ commit .py qua jupytext
│   └── 01_celeba_spoof_splits.py
│       Notebook CHỈ để khảo sát. Code chạy được phải chuyển vào src/facepipe/
├── .python-version                        # pin bản Python cho uv
└── tests/
    ├── conftest.py                          # fixture dùng chung
    ├── test_core_{config,registry,run_dir,trainer,isolation}.py
    ├── test_prepare.py                      # bộ chuyển raw → interim
    ├── test_export_espdl.py                 # pack/lock EDL2, gập Linear+BN1d, op check ESP-DL
    ├── test_{ptq_espdl,mixed_espdl,qat_espdl,espdl_shapes,espdl_profile}.py   # thang §3.7
    ├── test_{esp_ppq_patches,quant_ladder,quant_probe}.py
    ├── test_{yunet,train}.py · test_detection_{data,losses,eval,predict}.py
    ├── test_antispoof{,_eval,_split}.py · test_recognition{,_train,_postproc}.py
    └── {test_splits.py, test_transforms.py}
```

##### Ranh giới `core/` ↔ `tasks/`

**`core/` là hạ tầng train, không phải chỗ chứa model.** Nó không biết khuôn mặt là gì, không biết nhánh nào tồn tại. Cả 3 nhánh `import` cùng lúc **cùng những file đó** — không nhánh nào sở hữu, không nhánh nào thay thế nhánh nào. Xong detection thì code detection vẫn nằm nguyên đó, chạy lại lúc nào cũng được.

| Ở `core/` — viết 1 lần, 3 nhánh cùng dùng | Ở `tasks/<nhánh>/` — mỗi nhánh một bản riêng |
|---|---|
| Vòng lặp train: AMP, EMA, grad-clip, resume | Kiến trúc từng nhánh |
| Lưu/khôi phục checkpoint, tạo thư mục run | Dataloader và augment riêng nhánh |
| Nạp + merge YAML, override từ CLI | Hàm loss của nhánh (focal+IoU · BCE · ArcFace) |
| Cố định seed, ghi `env.txt`, `split.lock` | Augment và dataloader riêng nhánh |
| Ghi tensorboard + wandb | Chỉ số đánh giá (WIDER AP · HTER · TAR@FAR) |
| | Hậu xử lý ★ phải khớp firmware |

**Luật**: `core/` không được `import` bất cứ thứ gì từ `tasks/`, và không được chứa tên nhánh. Thấy `if task == "detection"` trong `core/` là code đặt sai chỗ — đẩy xuống `tasks/detection/`. Đây đúng là luật của `ai_engine/src/core/` ở firmware (§4.5.6): cùng một nguyên tắc, hai ngôn ngữ.

Cần thứ `core/` chưa có: chỉ 1 nhánh cần → để trong `tasks/<nhánh>/`. Từ 2 nhánh trở lên cần và không dính đặc thù nhánh nào → nâng lên `core/`, giữ nguyên giao diện, **không** thêm nhánh `if`.

`compress/` và `export/` cũng là hạ tầng: chúng giữ **thuật toán** (fold BN, CLE, bias correction, convert). Mỗi nhánh chỉ cấp tham số riêng qua `tasks/<nhánh>/quant.py` — tập calib, khung dò và thước của nhánh (§3.7).

##### Ba lệnh chạy song song, không thay thế nhau

```bash
python -m facepipe.tasks.detection.train    --cfg configs/detection/yunet.yaml
python -m facepipe.tasks.antispoof.train    --cfg configs/antispoof/minifasnet.yaml
python -m facepipe.tasks.recognition.train  --cfg configs/recognition/mobilefacenet.yaml
```

Thứ tự ở §8 là thứ tự **bắt tay vào việc**, không phải thứ tự thay thế. Xong giai đoạn 5 thì cả ba nhánh cùng nằm trong repo và `50_pack_and_flash.sh` gộp ba file của **một** runtime — ba `.tflite` hoặc ba `.espdl`, theo lock — vào một `models.bin`.

**Cách "lục lại" sau 6 tháng**: mở `contracts/models.lock.json` → lấy `run_id` → mở đúng thư mục run → có `config.resolved.yaml` (biết hyperparameter), `split.lock` (biết train trên tập nào), `env.txt` (biết môi trường), `ckpt/` (có weight). Không phải đoán, không phải hỏi lại ai.

Đọc một run cũ phải chịu được **mục mà schema đã bỏ**: thư mục run là bất biến, còn
`Config` thì đổi theo kiến trúc. `load_config` giữ `extra="forbid"` để bắt lỗi gõ sai trong
config người viết; `load_run_config` bỏ những mục cấp cao mà `Config` không còn khai, và chỉ
dùng cho `config.resolved.yaml`. Không có nó thì mọi run train trước một lần đổi schema đều
không mở lại được — 46 run mất khả năng export lúc ADR-0002 bỏ `teacher` và `distill`.

##### Mọi lần train phải dừng và chạy tiếp được

Train một nhánh chạy hàng chục giờ trên một máy laptop dùng chung. Một lần mất
điện, một lần cần máy làm việc khác, một cú đọc đĩa bị rớt — không cái nào được
phép bắt train lại từ epoch 0. **Điểm vào train nào chạy quá một giờ thì bắt buộc
có đường dừng và chạy tiếp.**

| Ràng buộc | Nội dung |
|---|---|
| Nhịp ghi checkpoint | Cuối **mỗi epoch**. Dừng giữa chừng mất nhiều nhất 1 epoch |
| Ghi checkpoint phải nguyên tử | Ghi ra `.tmp` rồi `rename`. Chết lúc đang ghi không được để lại file hỏng |
| Resume phải khôi phục đủ | weight · optimizer · scaler · scheduler · EMA · **RNG state** · epoch · step · best metric · history |
| Truy vết dòng dõi | Run tiếp nằm ở thư mục mới (run_id có dấu thời gian), nên nó **phải ghi lại run_id của run cha** — không thì lịch sử đứt đoạn giữa hai thư mục |

RNG state đi kèm checkpoint là bắt buộc chứ không phải làm cho đẹp: thiếu nó thì
run chạy tiếp bốc mẫu augment khác hẳn run không hề dừng, và hai lần train cùng
seed ra hai kết quả khác nhau — bảng đối chứng §3.7 mất ý nghĩa ngay.

---

### 4.5 `firmware/` — ESP-IDF

#### 4.5.1 Ba nguồn code, ba chỗ khác nhau

| Nguồn | Nằm ở | Git | Khai báo bằng |
|---|---|---|---|
| **ESP Component Registry** (Espressif + cộng đồng) | `managed_components/` | ❌ gitignore, ✅ commit `dependencies.lock` | `idf_component.yml` |
| **Third-party không có trên registry** (SDK hãng, fork) | `third_party/<name>/` | submodule, hoặc vendor kèm `UPSTREAM.md` | `EXTRA_COMPONENT_DIRS` |
| **Tự viết** | `components/` | ✅ commit | tự động |

**`components/` chỉ chứa code mình viết.** Tuyệt đối không copy code Espressif vào đó rồi sửa — làm thế là mất khả năng update mãi mãi.

`main/idf_component.yml`:
```yaml
dependencies:
  idf: ">=5.3"
  espressif/esp32-camera: "^2.0"
  espressif/esp-tflite-micro: "^1.4.0"
  espressif/esp-nn: "==1.3.2"
  espressif/esp_lcd_st7796: "^1.3"
  espressif/esp_lcd_touch_gt911: "^1.1"
  espressif/mqtt: "^1.1"
  espressif/cjson: "^1.7.19"
  joltwallet/littlefs: "^1.16"
```
`espressif/esp_lcd_st7796` có trên registry (đã kéo về bản 1.4.0), nên `drv_lcd` gọi nó chứ không tự viết panel driver.

`components/ai_engine/idf_component.yml`:
```yaml
dependencies:
  espressif/esp-dl: "==3.3.11"
```

**`esp-dl` khai ở chính component dùng nó, và ghim bản chính xác.** Chỉ `ai_engine` gọi ESP-DL,
nên manifest của component kéo nó vào mọi app dựng `ai_engine` — kiosk, `bench_ai`, `parity`,
`bench_mem`, `soak` — mà không app nào phải tự khai. `==3.3.11` vì cùng lý do với esp-nn ngay
dưới: file `.espdl` do ESP-PPQ 1.3.11 xuất, `model->test()` trên board đã chứng minh trùng từng
bit với **đúng bản này**; một lần giải lại cây dependency kéo esp-dl lên bản khác thì kernel,
định dạng FlatBuffer hay kế hoạch bộ nhớ có thể đổi mà không dòng code nào của dự án đổi. Nâng
bản là việc có chủ đích: xuất lại ba file, chạy lại `test()`, đo lại. Hai runtime **cùng được
build** trong mọi app vì `REQUIRES` của CMake không đọc được Kconfig; `AI_RUNTIME` chỉ chọn nguồn
nào biên dịch, nên chỉ thư viện được gọi tới mới vào ảnh lúc link.

**`espressif/cjson` vì payload là code sinh, không phải chuỗi gõ tay.** `tools/gen_contracts.py`
sinh `gen_payload.h` từ `contracts/schema/`, và bản C nó sinh ra dựng payload bằng cJSON. Dựng
JSON bằng `snprintf` thì không cần thư viện nào, nhưng khi ấy khuôn payload nằm ở hai chỗ —
schema và chuỗi định dạng — và §4.3 cấm đúng chuyện đó. IDF v6 đã bỏ `json` khỏi lõi giống như
đã bỏ `esp-mqtt`, nên `REQUIRES json` trơ fail ở bước resolve; tên trên registry là
`espressif/cjson`. `svc_sync` là component đầu tiên biên dịch `gen_payload.h`, nên đây cũng là
lần đầu ràng buộc này lộ ra.

**`espressif/mqtt` phải khai dù đây là thư viện của Espressif.** ESP-IDF v6 đã đưa `esp-mqtt` ra
khỏi lõi: `components/mqtt/` trong IDF chỉ còn `test_apps/`, nên `REQUIRES mqtt` trơ sẽ fail ở
bước resolve chứ không phải lúc link.

**`esp-nn` khai thẳng dù `esp-tflite-micro` đã kéo nó theo, và ghim bản chính xác.** Ràng buộc
gián tiếp là `>=1.1.1`, mà các bản esp-nn cũ có lỗi trong kernel INT8 — sai số ở đây không làm
build fail, nó chỉ làm model trả ra số khác trên board so với trên host, tức là đúng thứ khó
lần nhất.

Ghim **sàn** chặn được chiều tụt xuống nhưng không chặn chiều ngược lại, và chiều ngược lại mới
là chiều đã cắn: thêm một dependency bất kỳ làm trình quản lý giải lại cả cây, `^1.3.2` kéo
esp-nn lên 1.4.0, kernel mới xin scratch buffer khác đi, `head` của detect phình **~32 KB**, và
`ai_engine_init()` abort ngay lúc boot. Không dòng code nào của dự án đổi.

Vì vậy **mọi số trong `docs/measurements/arena.md` chỉ đúng với đúng bản esp-nn đã đo**, và
`==1.3.2` là cách duy nhất giữ chúng có nghĩa. Nâng bản esp-nn là một việc có chủ đích: đo lại
arena cả ba nhánh, cập nhật `arena_hint` trong `meta.json` với `contracts/models.lock.json`,
rồi mới đổi con số ở đây — không phải thứ được phép xảy ra như tác dụng phụ của việc thêm một
thư viện không liên quan.

```
third_party/
├── vl53l1x_uld/                # ST STSW-IMG009 — bản dual license, lấy nhánh BSD-3-Clause
│   ├── CMakeLists.txt          # ta viết, bọc thành component IDF tên vl53l1x_uld
│   ├── UPSTREAM.md             # ✅ url, phiên bản, ngày lấy, sha256, đã sửa gì
│   ├── patches/                # ★ buộc phải vá thì để patch, KHÔNG sửa thẳng file
│   ├── core/                   # VL53L1X_api.{c,h} + VL53L1X_calibration.{c,h}, nguyên bản
│   └── platform/               # CHỈ vl53l1_platform.h và vl53l1_types.h, nguyên bản
└── README.md
```

**Tầng platform của ULD là code của mình, nên nó không nằm ở `third_party/`.** ULD khai 9
hàm `extern` cho I2C và delay (`VL53L1_WrByte`, `RdByte`, `WrWord`, `RdWord`, `WrDWord`,
`RdDWord`, `WriteMulti`, `ReadMulti`, `WaitMs`) và ST ship kèm một `vl53l1_platform.c` mẫu.
File mẫu đó **không được vendor**: hiện thực thật phải đi qua `bsp_i2c_bus()` và
`bsp_i2c_lock()` (§5.3) vì bus I2C có bốn thiết bị, nên nó là code mình viết và nằm ở
`components/drv_tof/src/`. Vendor cả file của ST thì trùng ký hiệu lúc link, mà sửa nó tại
chỗ thì vi phạm CLAUDE.md §2.10. Bỏ đúng một file khỏi bản vendor và ghi vào `UPSTREAM.md` là cách
duy nhất giữ được cả hai luật, nên `patches/` để rỗng.

Cũng vì lý do đó mà **không dùng component trên registry**: cả ba bản có sẵn
(`saleca/vl53l1x_uld_esp_wrapper`, `grrtzm/vl53l1x_library`, `espp/vl53l`) đều tự khởi tạo
bus I2C từ chân GPIO, tức thêm một master thứ hai lên GPIO1/GPIO2 bên cạnh GT911, PCF8574
và chính VL53L1X. Bus dùng chung là ràng buộc của §2.3B, không phải sở thích.

#### 4.5.2 Cây thư mục

```
firmware/
├── CMakeLists.txt                    # project() + EXTRA_COMPONENT_DIRS=third_party
├── sdkconfig.defaults                # chung mọi build
├── sdkconfig.defaults.esp32s3        # riêng target (PSRAM octal 80M, cache 32/64KB)
├── sdkconfig.ci                      # build CI: tắt secure boot, bật assert
├── sdkconfig.dev                     # -Og, assert, canary, poisoning, console: bản trên bàn
├── sdkconfig.bench                   # -O2, console, trace task: bản nạp cho kiosk (§4.5.9)
├── sdkconfig.prod                    # -O2, log WARN, tắt console, chỉ nhận mqtts://; FE + Secure Boot là E13
├── sdkconfig.fleet                   # chỉ build phát hành ghép thêm: panic và watchdog khởi động lại (§7.7)
├── sdkconfig.tflm                    # ghép sau sdkconfig.bench: kiosk bàn chạy TFLM để đối chứng (§6.2.2)
├── sdkconfig.secrets                 # ❌ gitignore — token bootstrap của lô, người build tự đặt (§4.5.9)
├── partitions.dev.csv                # coredump lớn, không secure boot
├── partitions.prod.csv               # §6.1
├── dependencies.lock                 # ✅ commit — khoá phiên bản managed_components
├── .gitignore                        # build/ sdkconfig sdkconfig.old managed_components/ models/**/*.{tflite,espdl}
│
├── main/
│   ├── CMakeLists.txt
│   ├── idf_component.yml             # ★ khai báo dependency registry
│   ├── Kconfig.projbuild             # APP_CONSOLE, host SNTP mặc định
│   ├── app_main.c            [C]     # điểm vào: gọi app_boot rồi app_tasks_start
│   ├── app_boot.{c,h}        [C]     # ★ chuỗi khởi tạo, không chứa logic. Tách khỏi
│   │                                 #   app_main.c để `test_apps/soak` dựng đúng
│   │                                 #   chuỗi mà kiosk dựng, không phải bản chép lại
│   ├── app_tasks.{c,h}       [C]     # xTaskCreatePinnedToCore (§5)
│   ├── app_wiring.{c,h}      [C]     # ★ nối queue/event giữa các component
│   └── app_console.{c,h}     [C]     # ★ nạp NVS qua USB, Kconfig tắt ở bản prod (§6.2.1)
│
├── components/                       # ── 100% CODE TỰ VIẾT ──
│   ├── common/            [C]    L0  # kiểu dữ liệu, error code, event id, ring buffer, gen_payload.h
│   ├── bsp_board/         [C]    L1  # khởi tạo bus i2c/spi, quản lý mutex bus, nguồn
│   │   └── include/app_config.h      # ★ MỌI #define chân GPIO — DUY NHẤT 1 FILE.
│   │                                 #   Ở L1 vì L2 trở lên đều cần đọc, mà không
│   │                                 #   component nào được phụ thuộc lên main (§4.5.4)
│   ├── drv_ioexp/         [C]    L2  # PCF8574 + shadow register
│   ├── drv_camera/        [C]    L2
│   ├── drv_lcd/           [C]    L2
│   ├── drv_touch/         [C]    L3
│   ├── drv_tof/           [C]    L3
│   ├── drv_audio/         [C]    L3
│   ├── drv_servo/         [C]    L2  # chỉ đẩy xung LEDC 50 Hz
│   ├── sys_storage/       [C]    L2  # NVS + LittleFS + mmap model; sở hữu storage_format.h (§6.2.7)
│   ├── sys_time/          [C]    L2  # ba nguồn giờ: NTP, Date của api, DS3231; báo nguồn giờ ra, không tự lưu (§6.2.5)
│   ├── ai_engine/         [C++]  L3  # TFLM | ESP-DL chọn bằng AI_RUNTIME — src/ tách 3 thư mục theo model (§4.5.6)
│   ├── svc_facedb/        [C++]  L3  # bảng embedding + cosine search + CRUD
│   ├── net_wifi/          [C]    L3
│   ├── net_mqtt/          [C]    L3
│   ├── net_ota/           [C]    L3
│   ├── net_provision/     [C]    L3  # xin vé, hỏi lại vé qua HTTPS, GET bằng vé cho svc_voice; chạy trên ota_task (§7.3, §5.2)
│   ├── svc_door/          [C++]  L4  # IDoor + ServoDoor bọc drv_servo, FakeDoor cho test
│   ├── svc_vision/        [C++]  L4  # detect mỗi khung, chuỗi spoof → recog khi mặt ổn định (§4.5.5d)
│   ├── svc_attendance/    [C++]  L5  # state machine, chống trùng, ghi log
│   ├── svc_sync/          [C++]  L5  # hàng đợi offline → MQTT
│   ├── svc_voice/         [C]    L5  # đồng bộ clip tên với máy chủ: so danh sách, tải, kiểm sha256, xoá (§7.8)
│   └── ui_kiosk/          [C++]  L6  # 9 màn hình vẽ thẳng lên panel (§4.5.5h)
│
├── third_party/
├── assets/                           # ✅ commit — NGUỒN của partition `assets`
│   ├── fonts/{gen_font.py, kiosk_ui_{15,20,24,28}.{c,h}}  # 4bpp khử răng cưa, sinh từ MiSans Latin
│   ├── sounds/{gen_beep.py, beep.wav}  # tiếng bíp thay "Xin cảm ơn" khi thiếu câu (§6.2.8), thành snd/ok.wav qua STAGE; biểu tượng vẽ bằng code
│   ├── sounds/{vi,en}/{hello,thanks,look_ahead,turn_left,turn_right,saved}.wav, sounds/vi/added.wav  # voice/gen_voice.py sinh; thành snd/{vi,en}/ qua STAGE
│   └── build_assets.py               # → build/assets.bin (image SPIFFS)
│
├── models/                           # ❌ gitignore trừ README và meta.json ✅; lock chỉ ở contracts/
│   ├── README.md                     # ✅ lệnh kéo model từ ml/artifacts về
│   ├── detection/
│   │   ├── yunet_s8.espdl            # artifact của ml/, KHÔNG commit — đúng runtime của lock
│   │   └── meta.json                 # ✅ in_h, in_w, arena_hint, threshold_permille, sha256, run_id
│   ├── antispoof/{minifasnet_s8.espdl, meta.json}
│   └── recognition/{mobilefacenet_s8.espdl, meta.json}
│
├── test_apps/                        # test TÍCH HỢP toàn hệ (unit test nằm trong component)
│   ├── parity/                       # đọc contracts/golden/, so sánh postproc C vs Python
│   ├── bench_ai/                     # latency, bộ nhớ, stack, CRC đầu ra; sdkconfig.{espdl,tflm,tflm_ansi} chọn runtime
│   ├── bench_mem/                    # đo heap đỉnh, watermark stack
│   └── soak/                         # chạy 24h, theo dõi rò heap
│
└── scripts/                           # rỗng, xem dưới; script ngang khối ở /tools
```

**`scripts/` rỗng là có chủ ý.** Nạp hai ngăn model đã có `ml/scripts/50_pack_and_flash.sh` (§6.3):
bước gộp ảnh cần `contracts/models.lock.json`, sha256 từng nhánh và venv của `ml/`, nên một bản
bên firmware chỉ có thể gọi vòng sang `ml/` hoặc là bản sao thứ hai của cùng logic.

Một `check_pinmap.py` đối chiếu `app_config.h` với §2 thì **hoãn**, không bỏ. §2 ghi chân bằng ba
kiểu bảng khác nhau cộng văn xuôi, nên bộ phân tích sẽ báo oan mỗi lần sửa câu chữ — mà check báo
oan thì sau vài lần sẽ bị bỏ qua, tức tệ hơn không có. Khi chân bắt đầu đổi lại thì thứ đáng viết
là phép kiểm rẻ hơn hẳn: commit nào sửa dòng `_GPIO` của `app_config.h` phải sửa cả §2 trong cùng
commit (CLAUDE.md §1.3), đọc `git diff --cached --name-only` là đủ, không cần đọc hiểu bảng nào.

#### 4.5.3 Bố cục bên trong một component

```
components/svc_facedb/
├── CMakeLists.txt          # REQUIRES / PRIV_REQUIRES — xem bảng 4.5.4
├── include/
│   └── svc_facedb.h        # ★ CÔNG KHAI. extern "C", chỉ POD + handle mờ
├── priv_include/
│   └── facedb_internal.hpp # nội bộ, component khác KHÔNG thấy
├── src/{facedb.cpp, embedding_index.cpp, persist.cpp, svc_facedb.cpp, dot_s8_esp32s3.S}
├── test_apps/              # ★ chuẩn ESP-IDF: test app nằm TRONG component
│   └── facedb/{main/test_facedb.c, main/test_facedb_load.cpp, CMakeLists.txt, pytest_facedb.py}
├── Kconfig                 # tuỳ chọn hiện trong menuconfig (vd. FACEDB_MAX_RECORDS)
└── README.md               # chỉ khi có điều header, Kconfig và KẾ HOẠCH chưa nói: số đo, giới hạn, bring-up
```

Quy tắc header:
- `include/` → khai vào `INCLUDE_DIRS` = công khai. `priv_include/` → `PRIV_INCLUDE_DIRS` = riêng.
  Ngoại lệ duy nhất là `ai_engine`: header riêng nằm cạnh file `.cpp` trong `src/`, vì ở đó cây
  thư mục chia runtime và nhánh (§4.5.6).
- Header công khai của component **C++ chỉ được chứa cú pháp C**: POD struct, handle mờ (`typedef struct svc_facedb_s* svc_facedb_t`), bọc `extern "C"`. Không `std::`, không class, không template.
- Tên file header = tên component → nhìn `#include "svc_vision.h"` là biết ngay nó ở đâu.

#### 4.5.4 Bảng tầng và phụ thuộc

| L | Component | Ngôn ngữ | `REQUIRES` (chỉ được đi XUỐNG) |
|---|---|---|---|
| L0 | `common` | C | — (chỉ IDF core) |
| L1 | `bsp_board` | C | `common` + `driver`, `esp_driver_gpio/i2c/spi/ledc` |
| L2 | `drv_ioexp` | C | `common`, `bsp_board` |
| L2 | `drv_camera` | C | `common`, `bsp_board`, `espressif__esp32-camera` |
| L2 | `drv_lcd` | C | `common`, `bsp_board`, `esp_lcd` |
| L2 | `drv_servo` | C | `common`, `bsp_board` (LEDC) |
| L3 | `drv_touch` | C | `common`, `bsp_board`, `drv_ioexp`, `esp_lcd_touch_gt911` |
| L3 | `drv_tof` | C | `common`, `bsp_board`, `drv_ioexp`, `vl53l1x_uld` |
| L3 | `drv_audio` | C | `common`, `bsp_board`, `drv_ioexp`, `esp_driver_i2s` |
| L2 | `sys_storage` | C | `common`, `nvs_flash`, `spi_flash`, `esp_partition`, `littlefs` |
| L2 | `sys_time` | C | `common`, `lwip`, `bsp_board` |
| L3 | `ai_engine` | C++ | `common`, `sys_storage`, `esp-tflite-micro`, `esp-dl` |
| L3 | `svc_facedb` | C++ | `common`, `sys_storage` |
| L3 | `net_wifi` / `net_mqtt` / `net_ota` / `net_provision` | C | `common`, `sys_storage`, `esp_wifi` / `mqtt` / `esp_http_client` + `app_update` / `esp_http_client`; `net_provision` thêm `sys_time` để đặt giờ từ header `Date` |
| L4 | `svc_door` | C++ | `common`, `bsp_board`, `drv_servo`, `esp_timer` |
| L4 | `svc_vision` | C++ | `common`, `ai_engine`, `svc_facedb`, `drv_camera` |
| L5 | `svc_attendance` | C++ | `common`, `svc_vision`, `svc_door`, `sys_storage`, `sys_time` |
| L5 | `svc_sync` | C++ | `common`, `sys_storage`, `net_mqtt`, `sys_time` (mốc boot để đặt lại bản ghi chưa có giờ) |
| L5 | `svc_voice` | C | `common`, `sys_storage`, `net_provision` (tải danh sách và clip bằng vé của máy, §7.8) |
| L6 | `ui_kiosk` | C++ | `common`, `bsp_board`, `drv_lcd`, `sys_storage` |
| L7 | `main` | C | tất cả |

**Ba quy tắc bất di bất dịch:**
1. Không component nào được `REQUIRES` lên tầng trên hoặc ngang tầng — **không có ngoại lệ nào**. Driver cùng tầng không gọi nhau; thứ nhiều driver cùng cần thì nằm ở tầng thấp hơn tất cả chúng, như `drv_ioexp` ở L2 dưới ba driver L3 dùng nó. Hai component ở cùng tầng mà cần nhau nghĩa là một trong hai đặt sai tầng: hạ nó xuống, đừng mở ngoại lệ. Số tầng là **thứ tự toàn phần**, nên đọc số là biết ngay ai được phụ thuộc ai mà không phải tra bảng.
2. `ui_kiosk` **không gọi** `svc_attendance`, và `svc_attendance` **không biết UI tồn tại**. Hai bên gặp nhau qua queue/event khai trong `common/include/app_events.h`, do `main/app_wiring.c` nối. Đây là chỗ dễ đẻ ra vòng phụ thuộc nhất.
3. `tools/check_layers.py` đọc `REQUIRES` trong mọi `CMakeLists.txt`, dựng đồ thị, **fail CI nếu có cạnh đi ngược**. Quy ước không được kiểm tra tự động thì 3 tháng sau sẽ bị vi phạm.

#### 4.5.5 Thiết kế OOP bên trong các component C++

Header công khai là **mặt tiền C** (§4.5.3) để `app_main.c` và các component C gọi được. Toàn bộ OOP nằm sau mặt tiền đó, trong `src/*.cpp` và `priv_include/*.hpp`.


**Hai cái bẫy `trainctl.sh` sinh ra để đóng.** Cả hai đã xảy ra thật:

`pgrep -f` và `pkill -f` so mẫu với **toàn bộ dòng lệnh**, kể cả dòng lệnh của chính shell
đang gõ nó. Gõ `pkill -f facepipe.tasks.recognition.train` vào terminal thì mẫu khớp chính
cái shell đó và nó tự giết mình — train vẫn chạy, terminal thì chết. `trainctl.sh` liệt kê
cây tổ tiên của chính nó rồi loại ra trước khi gửi tín hiệu.

Resume phải nêu lại **đủ mọi tham số `model.params`**, không chỉ đường dẫn checkpoint. Model
được dựng từ config rồi mới nạp `state_dict`, nên thiếu một tham số là dựng sai kiến trúc và
`load_state_dict` báo `size mismatch`. `trainctl.sh resume` đọc lại chúng từ
`config.resolved.yaml` của chính run đó, nên không phụ thuộc vào việc người gọi có nhớ hay không.
##### a) Ràng buộc C++ trên MCU

```
-std=gnu++26 -fno-exceptions -fno-rtti
```

Đó là đúng bộ cờ mặc định của ESP-IDF 6.0.2: `CONFIG_COMPILER_CXX_EXCEPTIONS` và
`CONFIG_COMPILER_CXX_RTTI` để tắt, và không `CMakeLists.txt` nào của dự án đặt thêm cờ C++.
Biến `static` cục bộ giữ khoá thread-safe mặc định: ESP-DL có những biến như thế, kể cả trên
đường chạy hai lõi `module_forward_dual_core`, nên bỏ khoá chỉ đổi vài trăm byte lấy một cuộc
đua lúc khởi tạo.

| Cấm | Vì sao | Dùng gì thay |
|---|---|---|
| `new` / `delete` **sau khi boot xong** | Phân mảnh heap, 512 KB SRAM không chịu nổi | Dựng 1 lần vào bộ nhớ tĩnh bằng placement new |
| Exception, RTTI, `dynamic_cast` | Phình binary, `throw` không có đường xử lý hợp lý trên MCU | Trả `esp_err_t` |
| `std::string`, `std::vector`, `iostream` | Cấp phát ngầm | Mảng tĩnh + `etl`-style container tự viết trong `common` |
| `std::function` trong đường nóng | Có thể cấp phát heap | Con trỏ hàm + `void* ctx`, hoặc template |
| `virtual` trong vòng lặp tensor/pixel | Chặn inline, mỗi lần gọi thêm 1 lần đọc vtable | Template / hàm free |
| Biến static toàn cục có constructor phức tạp | Static init order fiasco | Đối tượng POD + hàm `init()` gọi tường minh từ `app_main` |

`virtual` **được phép** ở những chỗ có nhu cầu thay thế thật: model TFLM, cơ cấu mở cửa, thuật toán so khớp, màn hình UI, và các interface tiêm phụ thuộc để test bằng bản giả ở `svc_vision`, `svc_facedb`, `svc_sync`. Ba model × 1 vtable là chi phí không đáng kể; đổi lại là code test được trên máy host.

##### b) Tiện ích RAII dùng chung (`components/common/include/*.hpp`)

Nằm ở `include/` chứ không phải `priv_include/`: IDF không xuất `priv_include` ra ngoài
component, nên guard đặt ở đó thì đúng những component cần nó lại không thấy. Đây là ngoại
lệ duy nhất với luật "header công khai chỉ POD + `extern "C"`" ở §4.5.3 — chúng là C++ thuần
header, chỉ component C++ include, và code C không bao giờ chạm tới.

| Lớp | Bọc cái gì | Cứu được lỗi gì |
|---|---|---|
| `LockGuard` | `xSemaphoreTake/Give` có hạn chờ | Return sớm giữa hàm mà quên nhả mutex → deadlock |

Nó bọc tài nguyên mà **nhiều component cùng chạm tới**, nên nó ở `common`. Tài nguyên chỉ
một component sở hữu thì guard nằm luôn trong component đó: `Arena` bọc
`heap_caps_aligned_alloc(16,…)` và `MicroProfiler` bọc phép đo tick đều là của riêng
`ai_engine` (§4.5.6), còn mmap partition là của riêng `sys_storage` (§4.1 của `CLAUDE.md`
cấm component khác gọi `esp_partition_*`). Kéo chúng lên `common` chỉ tạo thêm một chỗ
phải đồng bộ, không cứu được lỗi nào.

```cpp
// common/include/lock_guard.hpp
class LockGuard {
public:
    LockGuard(SemaphoreHandle_t mutex, uint32_t timeout_ms) noexcept
        : mutex_(mutex), held_(xSemaphoreTake(mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE) {}
    ~LockGuard() { if (held_) xSemaphoreGive(mutex_); }
    LockGuard(const LockGuard&)            = delete;   // cấm copy → không nhả hai lần
    LockGuard& operator=(const LockGuard&) = delete;
    bool held() const noexcept { return held_; }
private:
    SemaphoreHandle_t mutex_;
    bool held_;
};
```

**Khung camera và queue không có guard, vì không có phạm vi C++ nào để bám.** Khung đi giữa
hai task C: `cam_task` lấy bằng `drv_camera_grab()` rồi gửi qua `q_frame_ai`, `ai_task` nhận và
chạy `svc_vision_step()`. Quyền sở hữu chuyển tay qua queue: task nào đang cầm khung thì trả nó
bằng `drv_camera_release()`, không khối lệnh nào ôm trọn đời một khung. Pipeline năm nhánh thoát sớm của
§3 lớp 5 chỉ **đọc** khung nên không có gì để trả. Queue cũng thế: cả chín queue của §5 nối dây
ở `main` bằng C, nên một lớp bọc gửi/nhận có kiểu chỉ có test của chính nó gọi tới.

Chỗ RAII cứu thật là mutex: `FaceDb` giữ khoá bảng và khoá IO qua nhiều đường `return`, và mỗi
đường đều nhả đúng khoá nó đã lấy.

##### c) `ai_engine` — kế thừa vì ba model khác nhau thật

```
        ┌──────────────────────┐
        │  <<interface>>       │
        │     ITfliteModel     │
        │  init/input/output   │
        │  invoke/name         │
        └──────────┬───────────┘
                   │
        ┌──────────▼───────────┐
        │   TfliteModelBase    │  interpreter_, profiler_, tensor I/O
        │   (không tạo trực tiếp)│
        └───┬───────┬───────┬──┘
            │       │       │
     DetectModel SpoofModel RecogModel
     op:6        op:9       op:10        ← MicroMutableOpResolver<N> riêng từng lớp
                 +score()   +embedding()
```

Ba lớp con khác nhau ở **danh sách op đăng ký** và **hậu xử lý**, không phải khác cho có. `TfliteModelBase` giữ phần lặp lại: dựng interpreter trên arena được đưa và `AllocateTensors`.

```cpp
// src/core/tflm/tflite_model.hpp
class ITfliteModel {
public:
    virtual ~ITfliteModel() = default;
    virtual esp_err_t     init(const tflite::Model* graph, Arena& arena) noexcept = 0;
    virtual TfLiteTensor* input(int index)  noexcept = 0;
    virtual TfLiteTensor* output(int index) noexcept = 0;
    virtual size_t        output_count() const noexcept = 0;
    virtual esp_err_t     invoke() noexcept = 0;
    virtual const char*   name()       const noexcept = 0;
};
```

**Interface không có `arena_used()`.** Khi hai model dùng chung một `MicroAllocator`, `interpreter->arena_used_bytes()` trả về mức dùng của **cả allocator**, giống hệt nhau ở cả hai — một con số trông như của riêng model nhưng không phải. Mức dùng thật của từng arena đọc ở `Arena::used()`, và `ai_engine_arena_stats()` đưa nó ra ngoài.

**`init` nhận `Arena&` chứ không nhận `(size, caps)`.** Model tự cấp buffer riêng thì mỗi model một `MicroAllocator`, mà §3.8 đòi ngược lại: **anti-spoof và recognition** phải dùng **chung** một allocator mới chồng được tail và dùng chung head. `Arena` sở hữu buffer, model chỉ mượn. detect có `arena_fast` một mình, nhưng vẫn nhận `Arena&` — cùng một giao diện cho cả ba nhánh, và cách chia lại arena không phải sửa chữ ký.

**`input`/`output` có chỉ số.** Anti-spoof đọc một crop, YuNet trả 9 tensor (3 đầu × 3 stride), nên một `input()` trơ không đủ diễn đạt.

```cpp
// src/detection/tflm/detect_model.hpp
class DetectModel final : public TfliteModelBase {
public:
    const char* name() const noexcept override { return "detect"; }
protected:
    tflite::MicroOpResolver& resolver() noexcept override { return detect_ops(); }
};
```

`resolver()` là **template method**: `core/` dựng interpreter mà không biết nhánh nào đăng ký op gì, đúng luật "`src/core/` không được biết tên bất kỳ model nào" ở §4.5.6. Danh sách op nằm ở `<nhánh>/tflm/ops.cpp`.

Decode và NMS là hàm tự do `decode_faces` / `suppress` trong `detection/detection.hpp`, cố tình **không** virtual: chúng nằm trong đường nóng, chỉ có một cách làm, và hai runtime dùng chung.

**Runtime ESP-DL dùng chung mọi hậu xử lý, qua một view trung tính.** Letterbox, decode, NMS,
crop anti-spoof, align, l2norm và softmax nhận `ai::TensorView` — con trỏ int8 NHWC, `dims`,
`bytes`, `scale`, `zero_point` — chứ không nhận `TfLiteTensor*`. TFLM dựng view từ
`TfLiteTensor` (scale và zero point của nó); ESP-DL dựng view từ `dl::TensorBase`
(scale = 2^exponent, zero point 0). Nên hai runtime chạy **cùng một bản** hậu xử lý, và
`contracts/golden/` kiểm cả hai bằng cùng một bộ ca. Hai cách đã cân và bỏ: một component
`ai_espdl` riêng buộc chép sáu file hậu xử lý thành hai bản phải giữ khớp nhau, còn giả một
`TfLiteTensor` quanh tensor ESP-DL thì trói runtime mới vào kiểu dữ liệu của runtime cũ.

```
   TFLM                                   ESP-DL
   ITfliteModel → TfliteModelBase         EspdlModel (core/espdl/, không biết tên nhánh)
     → DetectModel / SpoofModel /           bọc dl::Model, trả TensorView
       RecogModel (op resolver riêng)
             │                                     │
             └──────────── TensorView ─────────────┘
                              │
        letterbox · decode · nms · crop · align · l2norm · softmax
```

ESP-DL không có lớp con theo nhánh: nó đăng ký sẵn mọi module nên không có op resolver nào để
một lớp con khai, và phần khác nhau giữa ba nhánh chỉ còn là hậu xử lý, vốn đã là hàm tự do.
Mặt tiền `ai_engine.h` giữ **nguyên chữ ký** ở cả hai runtime, nên `svc_vision` không biết
runtime nào đang chạy.

**Không có mutex nào cho `ai_engine`.** §5.2 chỉ có một `ai_task` gọi pipeline, nên tensor đầu vào của interpreter có đúng một người ghi. Đây là ràng buộc chứ không phải may mắn: gọi `ai_engine_*` từ task thứ hai là hỏng dữ liệu, và phải ghi rõ ở header công khai.

##### d) `svc_vision` — tuần tự, tiêm phụ thuộc, test được không cần model

`svc_vision` không nhìn thấy lớp C++ của `ai_engine` (chúng là header riêng trong `src/` của nó, §4.5.6), nên nó tự khai bốn interface nhỏ của mình và bọc API C của `ai_engine` và `svc_facedb` bằng bốn adapter:

```cpp
class IDetector { virtual size_t detect(const ai_engine_frame_t&, float min_score, ai_engine_face_t* out, size_t cap) = 0; };
class ILiveness { virtual bool available() const = 0;
                  virtual esp_err_t score(const ai_engine_frame_t&, const float box[4], float* live) = 0;
                  virtual esp_err_t surface(const ai_engine_frame_t&, const float box[4], float* surface) = 0; };
class IEmbedder { virtual esp_err_t embed(const ai_engine_frame_t&, const float landmarks[10], int8_t* out, size_t cap, float* scale) = 0; };
class IMatcher  { virtual esp_err_t best(const int8_t* emb, float scale, uint32_t* id, float* score, char* name, size_t name_cap) = 0;
                  virtual esp_err_t keep(const int8_t* emb, float scale, uint32_t id, uint16_t template_idx, const char* name) = 0; };

class VisionPipeline {
public:
    VisionPipeline(IDetector&, ILiveness&, IEmbedder&, IMatcher&) noexcept;
    void configure(const svc_vision_thresholds_t&) noexcept;
    svc_vision_result_t step(const ai_engine_frame_t& frame) noexcept;   // MỘT khung: detect, và cả chuỗi khi mặt đã ổn định
    void reset() noexcept;
};
```

**Tuần tự, thoát sớm, đúng §3 lớp 5.** Mỗi `step()` chạy detect trên khung mới nhất. Khi mặt chính đã ổn định qua 2 lần detect (IoU ≥ 0,5) thì **cùng bước đó** chạy tiếp spoof → recog → tra `svc_facedb` trên chính khung đang giữ, và trả kết quả ngay: mặt xuất hiện → kết quả sau ≈ 0,6 + 0,93 ≈ **1,5 s**, mức thấp nhất mà ba model cho phép. Trong 0,93 s đó detect không chạy — đó là giá của một core cho AI, và giá được trả ở **đường preview** chứ không ở đường model: hộp mặt trên màn hình do một bộ bám rẻ trên core 0 kéo theo khuôn mặt ở nhịp khung hình giữa hai lần detect (§4.5.5h, E10-T1), nên mắt không thấy hộp khựng mà kết quả không chậm thêm.

**Nhưng hộp phải ra khỏi `step()` ngay khi detect xong, không đợi hai model kia.** Đo 13/09: trả hộp ở cuối `step()` làm nó **cũ 0,5–1,5 giây** khi mặt đã ổn định, và bộ bám phải tự trôi suốt chừng ấy — sai số đo được tới **±169 px** trên khung 480 px, tức hộp nằm hẳn ngoài mặt. Giả định của đoạn trên (bộ bám chỉ phải bắc qua một nhịp detect) vì thế **sai**, và không tham số nào của bộ bám cứu được. `VisionPipeline` nhận một hàm quan sát, gọi **ngay sau detect và trước spoof**, chở danh sách hộp với mặt chính đứng đầu. Kết quả chấm công không nhanh lên một mili giây nào — chỉ có cái hộp trên kính thôi, và nó đi từ cũ 1,4 s xuống cũ ~0,3 s. Hai cách đã cân và bỏ: xen kẽ detect giữa spoof và recog làm kết quả chậm thêm 0,6 s; đưa spoof/recog sang core 0 ăn CPU rỗi của Wi-Fi/LCD và thuế bus PSRAM cho cả hai bên.

**Một lần detect trượt không xoá tiến trình.** Detector trượt lẻ tẻ ngay cả trên khuôn mặt đứng yên, nên `count == 0` của một bước không có nghĩa người đã đi: nó chỉ có nghĩa bước ấy không thấy. Bỏ track ngay tại đó thì `kStableDetects` = 2 phải đếm lại từ đầu và người dùng căn mãi không chấm được. Track chỉ mất sau **2 bước trượt liên tiếp**; `NO_FACE` cũng chỉ báo ra lúc ấy.

**Bám một mặt chính, có quán tính.** Mặt chính là **mặt đang bám** nếu trong lần detect này còn hộp trùng nó (IoU ≥ 0,5); chỉ khi mất dấu mới lấy hộp lớn nhất làm track mới. Nhờ vậy người thứ hai to hơn bước vào không cướp lượt của người đang được xác thực, và hai người ngang cỡ đứng cạnh nhau không làm track nhảy qua lại. Người thứ hai được chấm khi người thứ nhất rời khung (hoặc lùi xa tới mức mất dấu): track mới ổn định sau 2 detect rồi xác thực, tức ~1,5 s sau khi anh ta thành mặt chính. Cùng một track thì sau `MATCH` không xác thực lại; sau `SPOOF`/`UNKNOWN` thử lại sau **3 lần detect**. **Và `UNKNOWN` chỉ được phát ra ở lần thử thứ hai trở đi** — `kUnknownTries` = 2: lần đầu dưới ngưỡng khớp thì khung ấy **không có kết luận**, giống hệt cách một lượt liveness lỗi hay một bảng không trả lời đã xử lý. Lý do là chính đoạn này thừa nhận có "từ chối oan": ngưỡng `match_min` 600‰ chỉ nhận **69%** khung của chính người đã đăng ký (E8-T12), và khung rớt là mặt còn trong bóng vì đo sáng chưa bám kịp lúc người vừa bước vào (E7-T17). Phát `UNKNOWN` ngay khung đầu là nói với một nhân viên thật rằng họ không có trong hệ thống, rồi chấm công cho họ 1,4 giây sau — máy tự cãi chính nó. Giá phải trả là người lạ chờ tới **~2,9 s** mới bị từ chối thay vì ~1,5 s; đổi lại người thật không bị mắng oan lần nào. Bộ đếm reset khi `MATCH` và khi đổi track. Đo 13/09: một bước detect mất 320 ms và một bước chạy cả spoof lẫn recog mất 1.180 ms, nên 6 lần detect là **2,8 giây đứng chờ** — người bị từ chối oan phải đứng im ngần ấy trước khi máy chịu nhìn lại, và họ đọc quãng đó là máy treo. 3 lần cho ~1,4 giây, vẫn đủ để không chạy recog trên mọi khung. **Bước chống giả có hai sàn, và một khung phải đạt cả hai.** Sau điểm sống của model, pipeline đo độ nét bề mặt của ô mặt (§3 "Cổng độ nét bề mặt"): `live ≥ live_min` **và** `surface ≥ surface_min` thì khung đi tiếp sang recog, hụt một trong hai là một lần trượt như nhau. Model đo trước, vì điểm của nó đi vào log và vào sự kiện `SPOOF_DETECTED` dù khung trượt ở sàn nào; ghi chú của sự kiện nói sàn nào đã chặn. **`SPOOF` cũng không ra từ một khung: `kSpoofTries` = 3.** Trong lượt chấm công, lần trượt bước chống giả chưa tới lần thứ ba là khung **không có kết luận**, và pipeline thử lại theo đúng nhịp 3 lần detect ở trên; lần qua cả hai sàn đi tiếp sang recog như mọi khi. Lý do giống hệt `kUnknownTries`: điểm sống của mặt thật dao động theo khung. Đo 23/10 trên kiosk bench, cùng một người, bốn khung chấm 0,023–0,424 mà lần thử ngay sau đều qua 0,589–0,877 rồi khớp (`docs/measurements/antispoof` §44). Phát `SPOOF` ngay khung đầu vì thế là gọi một nhân viên thật là ảnh giả, rồi chấm công cho họ một giây sau. Luật thử lại không cho tấm ảnh giả thêm lần chấm nào: sau một `SPOOF`, pipeline vốn đã thử lại cùng nhịp ấy, nên nó chỉ bị gọi tên muộn hơn hai nhịp; lần qua vẫn chỉ cần một khung đạt cả hai sàn. Bộ đếm tính dồn trên track và reset khi đổi track. **Đăng ký không theo luật này**: mỗi mẫu đã có trần `kEnrolSpoofTries` riêng, đếm cùng nhịp với màn `Capture` (§4.5.5h.2). **Một yêu cầu đăng ký đang chờ thì bỏ qua cổng này**: nó cần embedding của chính khuôn mặt vừa khớp, mà `matched_` = true khoá vĩnh viễn đường xác thực trên track ấy nên mẫu thứ hai không bao giờ tới. Yêu cầu ấy **chỉ xoá khi bảng đã nhận mẫu**: bảng đầy hoặc phép ghi hết giờ thì yêu cầu còn nguyên và khung xác thực kế tiếp thử lại, vì bỏ qua lỗi ở đây là báo "đã thêm" cho một người không nằm ở đâu cả. Mặt dưới `face_min_px` chỉ báo `FACE_SMALL`, không chạy gì thêm. **Tiền kiểm hình học của §3 "Chốt 1" đứng ngay sau cổng ấy**: ô vuông 1,0× mà `fitted_box` sẽ dựng quanh mặt phải nằm trọn trong khung, không đạt thì báo `FACE_OUT_OF_FRAME` và dừng, **không** chấm sống/giả. Điều kiện nêu bằng chính ô vuông chứ không bằng một lề rời: ô bị kẹp mới là thứ kéo viền vào crop, và nêu như vậy thì không đẻ thêm ngưỡng nghiệp vụ nào cho §4.9. Mọi mặt detect thấy (tối đa 4) đều nằm trong kết quả để UI vẽ hộp; chống chấm trùng cùng một người trong N phút là việc của `svc_attendance`.

**Trượt tiền kiểm hình học không phải là đổi người.** Danh tính của một track do **duy nhất** phép chồng hộp quyết định; `stable_` là bộ đếm riêng, đo hộp ấy đã đứng yên được mấy lần detect, và cổng hình học chỉ xoá bộ đếm ấy chứ không đóng track. Gộp hai thứ vào cùng một biến là cái bẫy: ô vuông 1,0× lấy cỡ theo cạnh dài của đầu nhưng phải lọt cạnh ngắn của khung, nên một người đứng hơi chệch dải giữa trượt cổng ấy liên tục, và mỗi lần trượt lại mở một track mới. Mở track mới thì `kUnknownTries`, `enrol_spoofs_` và `matched_` đều về 0 — người lạ đứng hơi lệch **không bao giờ** đủ hai lần thử để bị kết luận, màn hình đứng mãi ở "Đang nhận diện", còn người vừa chấm công xong thì bị xác thực lại. Track chỉ đóng khi mất mặt (2 bước detect trượt liên tiếp) hoặc khi hộp của lần detect này không chồng hộp lần trước.

**Khung ngắm là một cổng, không chỉ là hình vẽ.** Camera chụp 480×320 nhưng panel chỉ hiện 213 cột
giữa (cột 133–346, §2.3A), nên một khuôn mặt lệch sang bên qua được mọi cổng khác trong khi người
đứng trước kính không thấy mình trên màn — và track mới lấy mặt **lớn nhất cả khung**, nên mặt nằm
ngoài màn còn giành được lượt của người đứng giữa khung ngắm. Cổng hình học thứ tư vì thế là:
**ít nhất một nửa diện tích hộp mặt nằm trong khung ngắm**, quy ra pixel khung camera
(x 160–319, y 64–261). Một nửa là đủ rộng để người đứng chệch nửa đầu vẫn được chấm, và đủ chặt để
mặt nằm ngoài màn không bao giờ được xét: khung ngắm nằm trọn trong dải preview, nên mặt qua cổng
này luôn hiện trên kính ít nhất một nửa. Track mới chỉ lấy trong số mặt qua cổng ấy (lớn nhất
trong số đó); không mặt nào qua thì mới lấy mặt lớn nhất cả khung để báo `FACE_OFF_GUIDE`, và báo
nó **trước** `FACE_SMALL`: mặt không nằm trong khung thì câu đầu tiên người ta cần là đưa mặt vào.

**Ra khỏi khung ngắm là đi, không phải ra khỏi camera.** Người đứng trước máy chỉ thấy khung ngắm;
camera thấy rộng gấp đôi. Đo trên board 24/09: hai lần bước ra khỏi khung (camera vẫn thấy mặt ở
rìa ảnh) rồi quay vào, máy mở track mới, hiện `Đang nhận diện...`, rồi im vì luật "một lần đến" của
§4.5.5f vẫn coi người ấy chưa đi — màn nói nửa chừng vì hai tầng hiểu "đi" khác nhau. Nên mặt đang
bám **rời khung** là lượt đến kết thúc: track đóng, lần vào khung kế tiếp là track mới, xác thực
lại từ đầu, và `svc_attendance` nhận `FACE_OFF_GUIDE` như một lần rời đi. Vào khung cần
`guide_min` diện tích hộp mặt nằm trong khung, còn **rời** thì phải xuống dưới **một nửa**
`guide_min`: người đứng lấp lửng ở mép không bị đóng mở track mỗi bước, tức không bị cấp lặp.
Tỉ lệ một nửa là hằng số của `svc_vision`, cùng loại với `kSameFaceIou`, vì nó chỉ nói về độ trễ
của chính cổng ấy chứ không phải một quyết định nghiệp vụ mới. Mặt trượt cổng ô vuông 1,0× hay
cổng cỡ thì vẫn **giữ track**, đúng luật đoạn trên.

`main` là tầng duy nhất thấy cả hai hệ toạ độ, nên nó dựng hình chữ nhật này: lấy khung ngắm của
`ui_kiosk` (pixel panel), đổi sang pixel khung bằng đúng phép chiếu preview của `drv_lcd`, rồi đưa
vào `svc_vision_init` cùng các ngưỡng. `svc_vision` không biết panel tồn tại; `ui_kiosk` không so
hộp mặt với khung. Tỉ lệ một nửa là ngưỡng nghiệp vụ: NVS `vision/guide_min` (%), gieo từ `Kconfig`
`VISION_SEED_GUIDE_MIN_PERCENT` = 50 (§4.9, §6.2.1).

**Bốn đường thoát im lặng của `verify()` phải để lại dấu.** Liveness lỗi, phép đo độ nét lỗi, embed lỗi, và bảng không trả lời đều trả về không kết luận — đúng, vì không cái nào là một phán quyết về khuôn mặt này — nhưng cả bốn đều để màn hình ở "Đang nhận diện" mà không có gì trong log. Mỗi đường ghi một dòng `no verdict: <nguồn> <mã lỗi>`, nếu không thì một khoá bảng kẹt và một model hỏng trông giống hệt nhau từ phía người đứng trước kính.

**Kết quả là sự kiện, không phải trạng thái.** `step()` trả `SVC_VISION_NONE` ở phần lớn khung; `NO_FACE`/`FACE_SMALL`/`FACE_OFF_GUIDE`/`FACE_OUT_OF_FRAME` chỉ báo khi trạng thái quan sát đổi; `SPOOF`/`UNKNOWN`/`MATCH` báo đúng một lần mỗi lượt xác thực. Mỗi kết quả mang **số hiệu track** của khuôn mặt nó nói về, đúng con số bộ quan sát nhận trong cùng bước: phán quyết đi đường chậm qua `svc_attendance`, và tới màn khi người khác có thể đã bước vào (§4.5.5h.1). Nhánh spoof vắng trong ảnh `models_0` (§6.2.2) thì pipeline bỏ qua spoof và trả `live_score = −1`; cho cửa hay không với điểm âm đó là quyết định của `svc_attendance`, không phải của tầng này.

Năm ngưỡng (`detect_min_score`, `live_min_score`, `match_min_score`, `face_min_px`, `surface_min_score`) đi vào `svc_vision_init()` từ `main`, theo hai loại của §4.9. Ba ngưỡng đầu là của model: `main` đọc chúng từ header ngăn model đang chạy (§6.2.2), nên chúng đổi cùng model và lùi cùng ngăn. `face_min_px` và `surface_min_score` là ngưỡng vận hành: `main` đọc từ NVS namespace `vision` (§6.2.1), gieo từ `Kconfig` của `svc_vision` ở lần boot đầu; `SET_CONFIG` đổi được `face_min_px`. `surface_min` là **45‰**, đo 06/12 trên 62 khung thật, 25 khung màn hình và 41 khung ảnh thẻ in của chính OV5640 rồi thử trên kiosk (§3 "Cổng độ nét bề mặt", `docs/measurements/antispoof` §46): mọi khung ảnh in đứng ở 0,038 trở xuống, mặt thật thấp nhất ở 0,059. Kết quả mỗi bước mang `surface_score` cạnh `live_score`, −1 khi bước ấy không đo. `live_min` là **500‰**, đo 16/09 trên 62 khung thật và 25 khung giả **đều chụp bằng chính OV5640**, chấm bằng file INT8 trên `models.lock.json` qua đúng crop và lấy mẫu của firmware (`docs/measurements/antispoof` §42.2): mọi khung giả đứng dưới 0,316, mặt thật thấp nhất ở 0,636, nên 500‰ nằm giữa với biên hai phía 0,184 và 0,136. Con số tròn ấy có được nhờ bước căn bias của §3: không có nó thì cửa sổ chỉ rộng 19‰ và một sai số gieo vài phần nghìn là lật phán quyết. Bộ giả ấy là hai phiên màn hình điện thoại; ảnh in có sàn riêng là `surface_min`, và E8-T12 vẫn phải chốt lại khi có thêm đòn tấn công. `detect_min` là **350‰**, đo 13/09 trên board với thứ tự byte RGB565 đúng (§4.5.6): một khuôn mặt thật ở cự ly kiosk chấm **0,45–0,59**, tức một sàn 500‰ sẽ nằm **ngay giữa dải điểm của chính khuôn mặt ấy** — detector bắt được một bước rồi trượt bước sau, lặp lại suốt, và `kStableDetects` = 2 của §4.5.5d không bao giờ đủ điều kiện nên người dùng phải căn đi căn lại. Trong cùng phép đo, ứng viên nhiễu của nền chấm 0,14–0,37, nên 350‰ nằm giữa hai đám và giữ được biên cả hai phía. Một ứng viên giả lọt qua sàn này vẫn phải qua `face_min_px`, hình học §3 "Chốt 1", liveness và cosine, nên hạ sàn detect **không** hạ độ an toàn của cả chuỗi. `face_min_px` là **100**, đo 13/09 trên board: người đứng ở cự ly tự nhiên trước kiosk cho hộp mặt **107–110 px**, tức một cổng 113 hụt đúng 3–6 px **liên tục** — khung ngắm không bao giờ chuyển sang trạng thái đủ gần và người dùng căn mãi không xong. Cổng đo **hộp mặt** của detector chứ không đo cái đầu, mà khung ngắm thì người ta lấp bằng **cả đầu**: đo được đầu lấp kín khung 240 px panel thì hộp mặt chỉ 162 px panel, tức **108 px khung** — hệ số đầu/mặt ≈ **1,48**. Vậy 113 và khung 240 px là hai con số mâu thuẫn nhau; 100 px cho lại biên 7–10 px ở đúng cự ly người ta đứng. Giá phải trả: recognition kéo mặt 100 px lên 113×113, phóng 13%. 🔬 **Chưa đo** ảnh hưởng lên accuracy — E8-T12 phải chốt lại, và nếu nó tốn quá thì đường đúng là **thu khung ngắm về đúng cỡ hộp mặt** chứ không phải nâng cổng lên 113.

`match_min` là **450‰**, đo 24/09 bằng đúng file recog `.espdl` trên `models.lock.json` (mô phỏng ESP-PPQ) trên 18.998 cặp khác người có mặt thật của sáu benchmark độc lập (`docs/measurements/recognition` §8): người lạ dồn quanh 0,02 với độ lệch chuẩn 0,07–0,08, cặp khác người cao nhất là hai người thật trông giống nhau ở CALFW, **0,387**. 450‰ đứng trên cặp ấy 0,063, không cặp khác người nào lọt, và giữ 92–94% cặp cùng người ở hai tập chính diện. Ngưỡng nghiêng về phía loại oan vì hai kiểu sai không cùng giá: loại oan tốn thêm một nhịp (`kUnknownTries`), nhận nhầm mở cửa và ghi công cho người khác. Ngưỡng đi theo model recog, nằm trong chính ảnh của nó: đổi model thì đo lại ngưỡng, vì 600‰ của `1750` loại oan một phần ba người thật trên LFW với model này. Trên 29,6 triệu cặp khác người của LFW (§1.2, `docs/measurements/recognition` §8.2), 450‰ để lọt 20 cặp mang hai tên khác hẳn nhau, tức 6,75·10⁻⁷ mỗi phép so (≤ 9,8·10⁻⁷ ở 95%). Kiosk so một khuôn mặt với 3 mẫu mỗi người qua tối đa 2 khung, nên khi bảng đầy 333 người, một người lạ bị nhận nhầm nhiều nhất cỡ 0,2% mỗi lượt. Tỉ lệ nhận trên OV5640 là E8-T12 🔬.

Header công khai `svc_vision.h` chỉ có C: `svc_vision_init(thresholds)`, `svc_vision_step(const camera_fb_t*, svc_vision_result_t*)`, `svc_vision_reset()`. Khung do `ai_task` (C) giữ suốt `step()` rồi trả bằng `drv_camera_release()`; `svc_vision` không sở hữu khung và không chép khung.

```
components/svc_vision/
├── include/svc_vision.h                  # C: ngưỡng, kết quả, init/step/reset
├── priv_include/{vision.hpp, backends.hpp}   # 4 interface + VisionPipeline · 4 adapter thật
├── src/{pipeline.cpp, backends.cpp, svc_vision.cpp}   # chuỗi thoát sớm · adapter · mặt tiền C
├── Kconfig                               # giá trị gieo cho các ngưỡng vận hành
└── test_apps/pipeline/{main/test_pipeline.cpp, CMakeLists.txt, pytest_pipeline.py}
```

`test_apps/pipeline` dựng `VisionPipeline` với bốn adapter giả (kịch bản mặt xuất hiện, ổn định, đổi người, giả mạo, mất dấu) và đếm lần gọi từng adapter — chạy trên board **không cần partition model**, kiểm đúng thứ tự detect → spoof → recog và mọi lối thoát sớm. Đây là lý do thực dụng nhất để dùng OOP ở tầng này.

##### e) `svc_door` — chỗ interface trả nợ trực tiếp

Board có một bộ chấp hành (§2.3F): servo gạt thanh chắn. Trừu tượng ở đây không tồn tại để đổi phần cứng — nó tồn tại để `svc_attendance` chạy được trên host với một cánh cửa giả, và để `main`, viết bằng C, nối dây mà không phải biết C++. Giữ nguyên quy tắc *driver viết bằng C*, đặt trừu tượng lên tầng service:

```
components/drv_servo/   [C]   ← driver thuần, chỉ biết đẩy xung LEDC 50 Hz
components/svc_door/    [C++] ← IDoor + ServoDoor bọc driver trên + FakeDoor cho test
```
```cpp
class IDoor {
public:
    virtual ~IDoor() = default;
    virtual esp_err_t open(uint32_t hold_ms) noexcept = 0;   // mở, tự đóng sau hold_ms
    virtual esp_err_t close() noexcept = 0;
    virtual bool      is_open() const noexcept = 0;
};
class ServoDoor final : public IDoor { /* drv_servo_angle() + esp_timer đóng lại */ };
class FakeDoor  final : public IDoor { /* ghi lại lệnh cuối để test kiểm */ };
```

Ba lớp nằm trong `priv_include/door.hpp`. Header công khai `svc_door.h` theo luật §4.5.3 chỉ có cú pháp C: handle mờ `svc_door_t`, `svc_door_servo()` trả về cửa thật dựng tĩnh một lần, `svc_door_fake()` trả về cửa giả, và ba hàm `svc_door_open / svc_door_close / svc_door_is_open` gọi vào bảng ảo bên dưới. `svc_attendance` chỉ thấy `svc_door_t`. `main/app_wiring.c` đưa `svc_door_servo()` vào; `test_apps` của `svc_attendance` đưa `svc_door_fake()` vào cùng chỗ để chạy máy trạng thái chấm công trên board mà không cần servo. Không có `Kconfig` chọn cơ cấu vì chỉ có một cơ cấu thật.

**Đồng hồ giữ UTC, múi giờ là việc của tầng vẽ.** DS3231 và `sys_time_now_ms()` đều là UTC, nên
một bản ghi chấm công mang đúng một mốc thời gian dù kiosk đứng ở đâu. Chuỗi POSIX nằm ở NVS
`device/tz` (§6.2.1), `main` đọc rồi gọi `sys_time_set_zone()` — `sys_time` không tự đọc NVS
được vì `sys_storage` cùng tầng L2 và §4.5.4 cấm phụ thuộc ngang tầng. Thiếu khoá thì rơi về
`CONFIG_SYS_TIME_TZ`: một kiosk hiện sai giờ 7 tiếng còn tệ hơn một kiosk không boot. Khoá có
nhưng rỗng cũng là vắng, như `sntp_host`.

**Ba nguồn giờ, theo thứ tự tin cậy: NTP, header `Date` của `api`, RTC.** SNTP chạy dù RTC có
trả lời hay không, và một lần đồng bộ đã về thì nguồn lên NTP kể cả khi ghi lại RTC lỗi — lần
ghi ấy thử lại sau, không kéo nguồn xuống. Mạng chặn UDP 123 thì kiosk lấy giờ từ header `Date`
của chính các lượt gọi `api` qua TLS (sai dưới một giây, đủ cho chấm công và cho hạn vé), và
nguồn ghi là `API`. Header ấy chỉ được dùng khi chưa có NTP — trong lần boot này hay trong một RTC
do NTP đặt — và không bao giờ hạ nguồn xuống. Chưa có NTP thì `ota_task` hỏi `GET /devices/me` một
lượt sáu mươi giây sau khi có mạng, rồi mỗi ngày một lần, chỉ để lấy giờ và hạn vé. Kiosk đã nối
broker cộng dồn mười phút trong một lần boot mà chưa có nguồn nào thì phát `TIME_UNSYNCED` một lần;
lệnh `SYNC_TIME` chạy lại SNTP ngay.

**Khoảng thời gian đo bằng đồng hồ đơn điệu, không bằng giờ tường.** Máy trạng thái chấm công,
cửa sổ chống chấm trùng, nhịp làm mới màn hình và mọi hẹn giờ khác lấy `esp_timer`: giờ tường
nhảy khi SNTP chỉnh và đứng ở 0 khi chưa có nguồn, còn đồng hồ đơn điệu thì không. Giờ tường chỉ
để đóng dấu bản ghi và để hiện lên màn hình.

**Lượt quẹt lúc chưa có giờ được sửa trước khi gửi, nếu sửa được.** Chưa có nguồn nào thì giờ
tường là thời gian kể từ lúc boot, tức gần 1970, và bản ghi mang cờ không có NTP (§6.2.5). Lúc gửi
lên, một bản ghi như thế **thuộc chính lần boot này** (nửa trên của `local_id`) mà máy đã có giờ
thì được cộng mốc boot — giờ tường hiện tại trừ thời gian đã chạy, chỉ có khi giờ đã tin được (NTP
hay `API`) — trước khi gửi; cờ vẫn giữ để server biết giờ ấy là suy ra. Con trỏ gửi **dừng lại** ở
một bản ghi như thế cho tới khi có giờ, vì broker thường lên trước NTP và gửi ngay là gửi đi năm
1970; chờ quá mười phút có broker mà vẫn không có nguồn thì gửi nguyên. Bản ghi của một lần boot
trước không còn mốc để cộng: gửi nguyên, và server xếp nó vào diện giờ nghi vấn (§9.8).

`ServoDoor::open(hold_ms)` quay tới `APP_DOOR_OPEN_DEG` và đặt một `esp_timer` one-shot; hết `hold_ms` thì `close()` quay về `APP_DOOR_CLOSED_DEG`, rồi sau khi tay đã tới (SG90: 0,1 s/60°) gọi `drv_servo_release()` để motor không giữ dòng. `open()` trong lúc đang mở chỉ gia hạn giờ đóng. Trạng thái được một mutex có timeout bảo vệ vì `attend_task` và task của `esp_timer` cùng đụng vào.

##### f) `svc_attendance` — máy trạng thái bảng, **cố ý không dùng State pattern**

```cpp
enum class St : uint8_t { Idle, Detecting, Granted, Denied, Cooldown };
enum class Ev : uint8_t { PresenceOn, PresenceOff, NoFace, FaceSmall, Spoof, Unknown, Match, Timeout };
enum class Act : uint8_t { None, Watch, Grant, Refuse, Rest };
struct Transition { St from; Ev on; St to; Act act; };
static constexpr Transition kTable[] = { … };   // nằm ở flash, 0 byte RAM
```

State pattern (mỗi trạng thái một lớp virtual) nghe "chuẩn OOP" hơn nhưng ở đây **tệ hơn**: 5 lớp + 5 vtable, chuyển trạng thái thành cấp phát/hủy đối tượng, và không nhìn được toàn bộ sơ đồ trạng thái trong một màn hình. Bảng `constexpr` nằm trong flash, đọc một phát thấy hết, kiểm chứng bằng unit test dễ. Dùng mẫu thiết kế phải có lý do, không phải để cho đủ.

**Sơ đồ, đọc hết trong một bảng.** Sự kiện không có trong bảng ở trạng thái hiện tại thì **bị bỏ**, không phải lỗi: `svc_vision` bắn `NONE` ở phần lớn khung và ToF bắn `PresenceOff` bất cứ lúc nào.

| Từ | Sự kiện | Sang | Hành động |
|---|---|---|---|
| `Idle` | `PresenceOn` | `Detecting` | `Watch` — bật preview, chờ mặt |
| `Idle` | `FaceSmall` | `Detecting` | `Watch` — có người, còn xa |
| `Idle` | `Match` | `Granted` | `Grant` |
| `Idle` | `Spoof` / `Unknown` | `Denied` | `Refuse` |
| `Detecting` | `FaceSmall` | `Detecting` | `None` — chỉ UI nhắc lại gần |
| `Detecting` | `Match` | `Granted` | `Grant` |
| `Detecting` | `Spoof` / `Unknown` | `Denied` | `Refuse` |
| `Detecting` | `NoFace` / `PresenceOff` | `Idle` | `Rest` |
| `Granted` | `Timeout` | `Cooldown` | `Rest` |
| `Granted` | `Match` của người khác | `Granted` | `Grant` — người sau không chờ cửa người trước đóng |
| `Granted` | `Spoof` / `Unknown` | `Denied` | `Refuse` — người sau bị từ chối ngay, cửa người trước tự đóng theo giờ của nó |
| `Denied` | `Match` | `Granted` | `Grant` |
| `Denied` | `Spoof` / `Unknown` | `Denied` | `Refuse` — đồng hồ `Denied` đếm lại |
| `Denied` | `Timeout` | `Cooldown` | `Rest` |
| `Cooldown` | `Match` | `Granted` | `Grant` |
| `Cooldown` | `Spoof` / `Unknown` | `Denied` | `Refuse` |
| `Cooldown` | `Timeout` | `Idle` | `None` |
| `Cooldown` | `PresenceOff` | `Idle` | `None` |

**Không có trạng thái riêng cho lúc đang xác thực.** Xác thực nhiều khung của §4.5.5d nằm trọn trong `svc_vision`, kể cả nhịp thử lại, nên với tầng này một lượt xác thực chỉ là `Detecting` cho tới khi có phán quyết. Một trạng thái chờ có `Timeout` để "không kẹt nếu `ai_task` chết" không thêm được gì: `ai_task` treo giữa một lượt chạy thì watchdog 5 s của nó báo, bản `fleet` thì khởi động lại máy (§5.1); người bỏ đi thì `PresenceOff` của ToF đưa máy về `Idle`; còn camera chết thì `ai_task` vẫn nạp watchdog và phát `CAMERA_FAULT`.

**Một khuôn mặt cũng mở được máy, không chỉ ToF.** `PresenceOn` là **một cạnh**: chấm xong, máy về `Idle`, người vẫn đứng nguyên chỗ cũ nên không có cạnh nào nữa và ToF không mở máy lần thứ hai. Đo trên board 13/09: chỉ nghe ToF thì sau lần chấm đầu, mọi lần sau im cho tới khi reset. Bốn sự kiện thị giác ở `Idle` vì thế cũng mở máy — thấy mặt tức là có người, dù ToF chưa kịp nhả cạnh nào.

**Cổng "có người" của ToF cho model nghỉ, nhưng không được là lối vào duy nhất.** Phép đo 13/09 ở trên nói nghe mỗi ToF là hỏng đường chấm công, và bỏ `svc_vision_step` khi ToF không thấy ai thì còn chặt hơn — không còn phán quyết nào để `Idle` nhận. Nón nhìn 27° của VL53L1X (§2.3D) hẹp hơn góc camera: người đứng lệch trục hay ngoài `present_mm` thì ToF đọc 65535 mm trong khi camera vẫn thấy rõ mặt. Vì thế §5.4 giữ **chạm màn** làm nguồn đánh thức thứ hai và giữ GT911 thức suốt: ai mà cảm biến không thấy thì chạm một cái là máy dậy. Với người thật sự đến chấm công, đứng trước kiosk trong `present_mm` là nằm gọn trong nón nên ca này không xảy ra; ca hỏng thật đã gặp là màn lấy mẫu của §4.5.5h.2, nơi người vận hành đứng lùi ra, và nó được giữ thức bằng nguồn đánh thức riêng. Giá của việc cho model chạy liên tục thay vì nghỉ là **1,3 fps preview** (đo 18/09: 12,9 so với 14,187 fps) cộng toàn bộ khoản điện của §5.4 — không đáng, khi đã có đường đỡ.

**Nhưng mở máy không được tiêu mất chính phán quyết đã mở nó.** Mỗi sự kiện ở `Idle` làm đúng việc nó mang: `FaceSmall` mở máy rồi chờ, còn `Match` **cấp luôn** và `Spoof` / `Unknown` **từ chối luôn**. Đo trên board 13/09: khi `Match` ở `Idle` chỉ chuyển sang `Detecting`, lần khớp đầu bị tiêu vào việc mở máy, mà §4.5.5d **không xác thực lại một track đã khớp** nên lần khớp thứ hai chỉ tới khi người dùng cử động đủ để track mất dấu (IoU < 0,5) — người đưa mặt vào khung rồi đứng yên **không bao giờ chấm được**, phải nhúc nhích mới xong. Cùng một lẽ ấy, `Denied` và `Cooldown` nhận `Match`: 3,5 giây giữ màn hình từ chối không được phép nuốt một lần khớp thật, người bị từ chối oan phải được chấm ngay ở vòng thử lại kế tiếp chứ không đứng đợi hết giờ. Chống chấm trùng vẫn là việc của `attend.dedup_min` nên không đường nào trong số này đẻ ra bản ghi thừa.

**Một lần cấp quyền đòi một lần *đến*, không phải một lần *khớp*.** Ba đường `Match` ở trên có mặt để một lần khớp thật không bị nuốt, nhưng chúng cũng khiến khuôn mặt **chưa hề rời đi** được cấp quyền lại sau mỗi vòng `Granted → Cooldown → Idle`: `Cooldown` dài 1.500 ms trong khi một vòng AI đầy đủ mất ≈ 1.750 ms, nên máy không bao giờ nghỉ được trọn vẹn. Hậu quả đo trên board 14/09: cửa mở lại và loa kêu lại **mỗi ≈ 4 giây** suốt thời gian người ta còn đứng đó, còn dải kết quả thì nháy sang câu nhắc căn khung rồi quay lại. `dedup_min` không đỡ được vì nó chỉ chặn **bản ghi**, không chặn cửa, tiếng và màn.

**Người sau không chờ cửa của người trước đóng.** `Granted` giữ 2,5 s, mà §4.5.5d không xác thực lại
một track đã khớp: một `Match` bị bỏ ở `Granted` là người ấy đứng im trước máy **mãi mãi**, cho tới khi
bước ra rồi vào lại. Nên `Granted` nhận `Match` và cấp lại ngay; cùng người thì luật "một lần đến"
dưới đây chặn.

**Lời từ chối cũng không được nuốt.** Cùng lẽ ấy áp cho `Spoof` và `Unknown`. Thiếu ba dòng
`Granted` / `Denied` / `Cooldown` nhận hai sự kiện ấy thì người lạ hay ảnh giả bước vào trong 2,5 s
cửa mở cho người trước, hoặc trong 3,5 s máy đang từ chối người trước, bị bỏ phán quyết: họ đứng
trước màn trống cho tới lần thử lại kế tiếp sau khi máy đã về `Idle`, tới ~4 s. Cả ba vì thế sang
`Denied`. `Refuse` không đụng cửa: cửa của người trước tự đóng theo giờ giữ của `svc_door`, hoặc
khi `Denied` hết giờ, tuỳ cái nào tới trước. `Denied` nhận lại chính nó thì đồng hồ đếm lại, nên
ảnh giả giơ lì giữ máy ở `Denied` — đúng, vì `Match` vẫn cấp ngay từ đó.

**Máy trả lời từng sự kiện, `main` không đoán từ cạnh trạng thái.** Hai đường tự lặp (`Granted` →
`Granted`, `Denied` → `Denied`) và đường bị luật "một lần đến" chặn đều không đổi trạng thái, nên
`main` không có cạnh nào để vẽ hay phát tiếng. `svc_attendance_on_vision()` vì thế nói sự kiện vừa
rồi đi tới đâu:

| Trả lời | Khi nào | `main` làm gì |
|---|---|---|
| `GRANTED` | `Grant` chạy, cửa mở (có hay không có bản ghi mới) | thẻ đạt + tiếng mở cửa |
| `ALREADY` | `Grant` bị luật "một lần đến" chặn | không gì mới: khung giữ xanh như sau lần cấp, không thẻ, không tiếng |
| `REFUSED` | `Refuse`, hoặc `Match` bị quyết định 2 bên dưới từ chối | dòng từ chối theo loại phán quyết |
| `NOTHING` | hướng dẫn căn khung, hoặc sự kiện không có dòng | không gì |

Cạnh trạng thái chỉ còn một việc: vào `Detecting` là máy bắt sang người mới, và màn hạ mọi lời cũ
(§4.5.5h.1).

Nên `Grant` bị chặn khi **cùng một `employee_id` còn trong cửa sổ `dedup_min`** *và* người ấy
chưa **đi** kể từ lần cấp trước. "Đi" là một trong bốn thứ: `NoFace`, `PresenceOff`, mặt rời khung
ngắm (`FACE_OFF_GUIDE`, §4.5.5d), hoặc thấy một phán quyết về người khác. Lùi xa quá cổng cỡ
(`FACE_SMALL`) **không** phải đi: mặt vẫn nằm trong khung người ta đang nhìn. Chặn đặt ở **bước chuyển trạng thái**:
không đổi trạng thái, không mở cửa, không ghi, không phát tiếng. Sự kiện trả `ALREADY`, và màn
**giữ im**: lượt đến này đã được nói một lần, nên khung giữ xanh như lúc vừa chấm, không thẻ,
không tiếng. `ALREADY` vẫn phải tới màn, vì nó gắn khung xanh vào track mới: người vừa chấm mà
nhúc nhích tới mức track đổi (IoU < 0,5) thì pipeline mở track mới và xác thực lại. Nó chỉ dời
khung xanh sang track ấy, **không hạ thẻ** đang chạy đồng hồ. Đo trên board 24/09: cả 5 lượt cấp
trong log đều có track mới ngay lần detect kế tiếp và `ALREADY` ~0,9 s sau, tức nằm gọn trong
1,5 s của thẻ — nên nhúc nhích lúc thẻ còn trên kính thì không thấy gì. Nhúc nhích sau khi thẻ hết
giờ thì `Đang nhận diện...` hiện thoáng qua trong một lượt model, và câu ấy không bỏ được: trước
khi recog xong thì không gì phân biệt người vừa chấm nhúc nhích với người kế tiếp bước vào đúng
chỗ, mà giấu câu ấy khỏi người kế tiếp là cho họ thấy khung xanh rồi bỏ đi tưởng đã chấm. Người khác bước tới vẫn
được cấp ngay, vì phép so là theo mã nhân viên. Ra khỏi khung ngắm rồi quay lại là một lần đến mới:
cửa mở, loa kêu, thẻ hiện như thường; bản ghi theo quyết định 1 bên dưới.

**Bốn quyết định nghiệp vụ tầng này giữ, không đẩy xuống dưới:**

1. **Chống chấm trùng.** Cùng một `employee_id` trong `attend.dedup_min` phút thì `Grant` vẫn mở cửa nhưng **không sinh bản ghi mới** — người ta quét lại vì cửa chưa kịp mở, không phải vì muốn chấm hai lần. Cửa sổ là ngưỡng nghiệp vụ nên nằm ở NVS (§4.9, §6.2.1).
2. **Điểm liveness âm.** §4.5.5d trả `live_score = −1` khi ảnh `models_0` không có nhánh spoof. Mặc định là **từ chối**, vì một kiosk không biết phân biệt mặt thật với ảnh in thì không nên mở cửa. `attend.allow_no_spoof` = 1 cho phép bàn thử mở, và bản ghi sinh ra vẫn mang `liveness_score` âm để server biết.
3. **`flags` của bản ghi (§6.2.5).** bit0 theo `svc_door_open` trả về; bit1 bật khi bản ghi chỉ nằm ở LittleFS chưa lên được server; bit2 theo `sys_time_source()`, tức bật khi nguồn giờ chưa từng được NTP xác nhận.
4. **`local_id`.** `boot_count << 32 | seq`, `seq` đếm trong phiên. Không bao giờ trùng, kể cả sau mất điện hay mất NVS (§6.2.5).

Thời lượng `Granted`, `Denied` và `Cooldown` là nhịp giao diện, không phải ngưỡng nghiệp vụ, nên là hằng số của component chứ không vào NVS.

##### g) `svc_facedb` — Strategy cho thuật toán so khớp

```cpp
class IMatcher {
public:
    virtual MatchResult best(const int8_t* emb, float scale) const noexcept = 0;
};
class CosineLinearMatcher final : public IMatcher;   // quét tuyến tính, ≤ 2.000 người
class CosineTopKMatcher   final : public IMatcher;   // dự phòng khi vượt quy mô

class FaceDb {
    EmbeddingTable table_;      // PSRAM, int8 + scale (§6.2.4)
    IPersist&      store_;      // LittleFS — cũng là interface để test bằng RAM fake
    Mutex          mtx_;        // mọi hàm công khai mở đầu bằng LockGuard
};
```

`EmbeddingTable` giữ nguyên ảnh file của §6.2.4 trong PSRAM — header 32 B rồi các bản ghi 576 B — nên ghi bền là một lệnh `write_atomic` của đúng khối đó, và chuẩn bình phương của từng bản ghi được tính sẵn lúc nạp. Tích vô hướng int8·int8 chạy bằng SIMD PIE của ESP32-S3 (`ee.vmulas.s8.accx`, 16 MAC mỗi lệnh) trong `dot_s8_esp32s3.S`: 32 B header và 576 B bản ghi đều chia hết cho 8 nên mọi embedding nằm 8-byte aligned, đủ cho `ee.vld.l.64.ip`; bản C thuần chỉ còn cho target khác. Kết quả số **đúng bằng** bản C — accumulator 40 bit, không làm tròn — nên `cosine.py` bên `ml/` vẫn là bản tham chiếu. Đo 10/09 ở `-O2`, 1.000 bản ghi: vòng C thuần **20,9 ms**, quá mốc 20 ms của E8-T11; số của kernel PIE ghi ở `TASKS.md`.

##### h) `ui_kiosk` — kế thừa đúng bài

```cpp
class Screen {
public:
    virtual ~Screen() = default;
    virtual void on_enter() {}
    virtual void on_exit()  {}
    virtual bool on_touch(int x, int y, bool down) { return false; }   // đặt xuống · nhấc lên; true = vẽ lại
    virtual bool drags() const { return false; }                       // true = cú bấm này đang kéo
    virtual bool on_drag(int x, int y) { return false; }                // điểm giữa của một cú kéo
    virtual bool tick(uint32_t dt_ms, const Sight& seen) { return false; }
    virtual void paint(Canvas& to, const Sight& seen) = 0;   // cover map, không phải lv_obj
    virtual bool opaque() const { return false; }             // true = phủ kín panel, không video
};
// Scan · Menu · Enrol · Capture · People · Settings · Wifi · Device · Update
class ScreenManager {
    Screen*  screens_[kScreenCount];   // dựng sẵn lúc boot, không tạo/hủy lúc chạy
    Screen*  cur_;
public:
    void go(ScreenId id) noexcept;     // cur_->on_exit(); cur_ = …; cur_->on_enter();
};
```

Chín màn hình cùng vòng đời, thêm màn hình mới không đụng `ScreenManager`. Đây là chỗ virtual đáng giá nhất và cũng rẻ nhất (mỗi lần chuyển màn mới gọi 1 lần).

**Chạm và kéo là hai thứ khác nhau, và `ui_kiosk` phân xử cho mọi màn.** Một lần bấm tới màn dưới
dạng `on_touch(x, y, true)` đúng một lần, tại chỗ ngón đặt xuống. Ngón còn nằm trong `kTapSlopPx`
quanh chỗ ấy thì vẫn là chạm: lúc nhấc, màn nhận `on_touch(x, y, false)` tại **chỗ đặt xuống**, nên
nút và dòng nào nhận cú đặt thì chính nó kích hoạt, dù ngón trôi trong ngưỡng ấy. Ngưỡng là **~5 mm**
(28 px trên màn 4" 320×480, ~5,7 px/mm): tâm chạm của đầu ngón trôi 1–3 mm khi ngón ép xuống và lăn,
còn một cú vuốt đi xa hơn nhiều. Ngưỡng nhỏ hơn thì cú chạm hơi lăn ngón — nhất là trên phím rộng
26 px (4,6 mm) — bị coi là kéo và mất. Ngón trượt ra ngoài ngưỡng thì cú bấm thành kéo. Màn nào đang kéo thật (`drags()` đúng — thanh trượt độ sáng và âm lượng khi cú
bấm đặt lên chúng) nhận mọi điểm giữa qua `on_drag` rồi nhận cú nhấc như thường. Màn còn lại nhận
ngay `on_touch(-1, -1, false)`: nút sáng tắt, không gì kích hoạt, và phần còn lại của cú kéo bị bỏ.
Không có luật này thì một cú vuốt qua danh sách Wi-Fi chọn mạng nằm dưới chỗ ngón dừng, một cú vuốt
qua danh sách lấy mặt mở chụp cho người ở cuối đường vuốt, còn ngón lướt qua thanh trượt thì kéo
luôn thanh ấy. Kiosk không có danh sách cuộn, nên kéo không có nghĩa gì ngoài thanh trượt.

**Kéo thanh trượt chỉ vẽ lại dải hàng của nó.** Mỗi nấc kéo đổi đúng một hàng. Vẽ lại cả màn thì
`ui_task` tốn ~21 ms dựng map và `cam_task` tốn ~51 ms (trung vị) ghi cả panel, và hai việc ấy nối
đuôi nhau vì map sau chỉ được dựng khi map trước đã lên kính. Đo 01/12 trên kiosk: thanh trượt lên
kính 11,6 lần mỗi giây, 86 ms một lần, trong khi cảm ứng đọc ngón mỗi 40 ms. Nên màn nào phủ kín
panel mà có thứ để kéo thì khai `band()`, tức các hàng cú kéo làm đổi. Một nhịp chỉ bẩn vì `on_drag`
thì `ui_task` nới dải ấy ra bội của `DRV_LCD_STRIP_ROWS`, rồi xoá, vẽ và gửi đúng các hàng đó.
`Canvas` cắt mọi nét vẽ vào dải, nên `paint()` của màn vẫn là một hàm duy nhất. Dải phải trùm trọn
các dải 20 dòng của panel, vì `drv_lcd_paint` tô nền cả dải nó ghi: dải lệch thì các hàng nằm ngoài
dải hàng nhưng trong cùng dải panel bị tô nền mất nét. Màn xem trước không dùng cách này, vì mỗi
khung video vẽ lại cả panel và một map thiếu hàng là mất chữ. Nhịp nào bẩn vì lý do khác thì vẽ cả
màn như thường, và cú nhấc ngón cũng vẽ lại cả màn một lần. Đo lại cùng ngày sau khi đổi, cảm ứng
đọc mỗi 20 ms: dựng một dải mất ~9 ms và ghi mất ~24 ms (trung vị; không phải chờ tia quét chống
xé hình của §2.3A thì chỉ 5 ms), thanh trượt lên kính 23,3 lần mỗi giây (43 ms một lần), và một
điểm ngón tới lúc lên kính mất 42 ms (trung vị).

**Không dùng LVGL, và đó là hệ quả của chính đoạn dưới.** §4.5.5h đã chốt vùng preview vẽ
thẳng, không qua LVGL — mà **màn hình chính của kiosk chính là preview**. Để LVGL vào thì hai
bộ vẽ cùng ghi một panel SPI và phải xếp hàng sau một khoá chung, còn mỗi lần chuyển màn là
một lần bàn giao panel — chỗ mà xé hình hay quay lại. Nên mọi màn dùng **một bộ vẽ duy nhất**:
`Canvas` là một **cover map 1 byte mỗi pixel** mang chỉ số bảng màu cộng độ phủ (xem đoạn bảng
màu ở §4.5.5h), chữ lấy từ bảng glyph 4bpp `assets/fonts/` sinh sẵn từ TTF, và `drv_lcd` cắt
map ấy theo từng dải 20 dòng (§6.4) ngay trong vòng gom khung. Cái giá phải trả là bàn phím, danh
sách, thanh trượt và nút bấm **tự viết**, mỗi thứ cỡ trăm dòng; cái được là không thêm thư
viện, không thêm 48 KB heap, và **không bao giờ có hai người ghi panel**.

**Tự vẽ thì phải tự có hệ thống, không thì ra giao diện chắp vá.** Không có LVGL nghĩa là
không có ai chặn một màn hình đặt chữ đè lên nhau hay tràn khỏi panel, và đó là lỗi đã xảy ra
thật: đo bảng glyph cũ, dòng `Đưa khuôn mặt vào khung` rộng **331 px trên panel 320 px** — câu
chữ người dùng nhìn cả ngày bị cắt cụt hai đầu. Nên `ui_kiosk` khai **`theme` và `widgets`**
làm tầng bắt buộc đi qua: `theme` giữ bảng màu, thang chữ và nấc giãn cách; `widgets` giữ
những thứ lặp lại (nút, dòng danh sách, thanh trượt, công tắc, biểu tượng) cộng **phép xếp
dọc** tự cộng dồn toạ độ. Màn hình mô tả *có những gì*, không tự tính `y`. Chữ dài **tự cắt
đuôi bằng `…`** ngay trong hàm vẽ chứ không trông vào người viết màn hình đếm ký tự, vì tên
người và tên Wi-Fi là dữ liệu chạy lúc chạy, không đoán trước được.

**Một dòng, dùng lại ở khắp nơi.** Menu, Cài đặt, Thêm người, Danh sách và Wi-Fi đều là *danh
sách những dòng chạm được*, nên cả năm vẽ bằng **cùng một widget**: ô biểu tượng (hay quạt sóng ở
Wi-Fi), nhãn, giá trị xám, và một biểu tượng đuôi khi dòng cần nói thêm, như ổ khoá của mạng có mật
khẩu. Ở những danh sách mà thứ người ta đọc là **cái tên** — người chờ chụp, người trong bảng, mạng
Wi-Fi — giá trị xuống dòng dưới tên bằng chữ nhỏ thay vì đứng bên phải, nên tên giữ trọn bề rộng
dòng thay vì nhường chỗ cho trạng thái. Nhờ vậy bo góc, chiều cao (`theme::kRowH`), lề trong và màu
lúc nhấn giống nhau ở mọi màn mà không ai phải nhớ con số — đổi một chỗ là đổi cả máy. Màn hình nào
cũng tự đi ra khỏi kiểu chung thì giao diện thành chắp vá, và đó đúng là thứ tầng này dựng ra để
chặn.

**Không ai bàn giao panel cho ai.** Ý đầu là màn không video thì `ui_task` giữ một khoá SPI của
LCD và tự đẩy khung hình — nhưng mỗi lần chuyển màn khi ấy là một lần đổi chủ giữa hai task đang chạy,
đúng chỗ xé hình hay sinh ra. Thay vào đó **`cam_task` vẫn là người duy nhất ghi panel ở mọi
màn**, và màn không video chỉ **tô kín nền vào cover map của chính nó** — video vẫn chạy dưới
lớp ấy nhưng không thấy được. Cái giá là một lượt gửi SPI không ai nhìn; cái được là panel không
cần khoá nào vì chỉ một task ghi nó, và không có đường mã nào chuyển quyền lúc đang chạy.

**Màn phủ kín vẽ theo nhịp UI, không theo nhịp camera.** Khi overlay đang hiện là loại đục,
`cam_task` chờ `ui_kiosk` publish overlay mới tối đa một chu kỳ khung rồi mới lấy khung cho AI;
có overlay mới là vẽ ngay. Bàn phím và danh sách vì thế hiện phím vừa bấm sau một nhịp `ui_task`
cộng một lượt vẽ, thay vì chờ thêm tới một khung camera (~75 ms ở 13 fps). Dưới màn phủ kín model
nghỉ (§5.4), nên khung camera lúc ấy chỉ để vẽ; `cam_task` vẫn là người duy nhất ghi panel.

**Camera im thì màn hình vẫn chạy.** `ui_task` chỉ công bố overlay mới khi `cam_task` báo cái trước
đã lên kính (`ui_kiosk_shown`), và với overlay có video thì lời báo ấy chỉ đến sau một lần blit. Quá
`CAMERA_STALL_MS` (1 s) không có khung, `cam_task` thôi chờ camera: nó vẽ mỗi overlay mới lên nền tối
rồi báo đã hiện, và hỏi `drv_camera_has_frame()` giữa hai lần công bố thay vì chặn tới 4 s trong
`esp_camera_fb_get`. Khung đầu tiên quay lại đưa nó về đường video. Không có luật này thì camera hỏng
kéo cả màn hình đứng theo: đồng hồ dừng, menu không mở, trong khi chạm vẫn tác động lên những màn
không ai nhìn thấy.

**Trạng thái từ task khác tới `ui_task` qua hộp thư, không ghi thẳng.** Thông tin máy và mạng
(`attend_task`), dải vé (`ota_task`), trang danh sách chờ, mức sáng, âm lượng và ngôn ngữ của
`SET_CONFIG` (`sync_task`), và khuôn mặt detect vừa thấy (`ai_task`) đều là những giá trị nhiều
byte mà `ui_task` đang vẽ từ đó. Chặng của `svc_vision` thì vừa một từ máy nên đi bằng một atomic,
như điểm chạm, và chỉ `ui_task` đánh dấu màn cần vẽ lại. Mỗi thứ đi qua một hộp thư khoá bằng spinlock: bên gửi sửa giá trị
trong hộp, `ui_task` chép nó ra ở nhịp kế, và hộp chỉ báo có thư khi byte thật sự đổi — nên bảng
thông tin máy không bắt vẽ lại cả panel mỗi 3 giây, và quạt Wi-Fi chỉ vẽ lại khi sóng đổi vạch.
Danh sách chờ chỉ `sync_task` đọc và ghi; màn `Enrol` xin trang nào thì `sync_task` trả lời ở đó.

**Cover map gửi xuống theo hộp bao, không gửi cả màn.** `Canvas` nhớ hình chữ nhật nhỏ nhất
chứa mọi ô khác 0; `drv_lcd_mask_t` mang thêm `stride` nên nó nhận thẳng một vùng con của bản
đồ 320×480 mà không phải chép ra. Màn `Scan` chỉ đụng thanh trên, khung ngắm và dải dưới, nên
mỗi khung chỉ quét đúng ngần ấy byte thay vì 153 KB.

**Đường đi giữa các màn:**

```
Scan ──ba gạch──> Menu ──"Thêm người"──> Enrol ──chọn tên──> Capture ──Xác nhận · Thoát · Huỷ──> Menu
 ▲                 │
 │                 ├──"Danh sách"──> People ──quay lại──> Menu
 │                 │
 │                 └──"Cài đặt"──> Settings ──"Wi-Fi"──> Wifi ──quay lại──> Settings
 │                                    │
 │                                    └──"Thiết bị của tôi"──> Device ──quay lại──> Settings
 │
 └── "Đóng" ở Menu, hoặc 30 s không chạm ở bất kỳ màn nào của người vận hành (§5.4)
```

`Update` phủ lên mọi màn trong lúc tải và cài bản mới, rồi trả panel về `Scan` (§7.7).

`Enrol` là màn **danh sách chờ**, không phải màn bàn phím. Gõ tên là thao tác tệ nhất có thể
đặt lên một màn 3,5 inch, và nó còn sai về dữ liệu: §7.5 đã cho server giữ hồ sơ nhân viên và
đẩy xuống lệnh `ASSIGN` kèm `employeeId` cùng tên đủ dấu. Người vận hành vì thế **chọn một
dòng** rồi đưa mặt vào khung — máy đã biết người ấy là ai, không ai phải đánh vần lại.

**Không có đường lui gõ tên.** Mọi người đăng ký trên máy đều là người server đã giao, vì máy
không có chỗ nào đặt được một mã số mà server ghi nhận (§7.5). Mất mạng vẫn đăng ký được người
đã nằm trong danh sách chờ từ trước, vì danh sách ấy ở trên máy và tin báo lên đi đường ít nhất
một lần. Thứ duy nhất mất đi là thêm một người server **chưa từng biết**, và người đó vốn không
có hồ sơ nào để chấm công vào.

Danh sách chờ trống thì màn này **không được là trang trắng**: nó nói thẳng rằng máy chủ chưa giao
ai, và chỉ sang đúng chỗ giao người là trang nhân viên trên dashboard. Dòng của danh sách chỉ mang
**tên**, và dòng của người đang chờ chụp lại mang thêm chữ *Chụp lại* bên dưới: máy không có mã nhân
sự, còn mã dòng của server thì không nói gì với người đứng ở cửa. `CaptureScreen` xin từng mẫu qua
`svc_vision_enrol_next()` và chỉ đếm mẫu khi pipeline **đã giữ** nó; câu "Đã thêm" hiện lúc mẫu thứ
ba được giữ, không phải lúc người vận hành bấm chụp.

**Đếm lần từ chối phải cùng nhịp với pipeline, và nhịp ấy là từng mẫu.** Màn `Capture` bỏ cuộc
theo số lần bị gọi ảnh giả, `svc_vision` ngừng xác thực theo `kEnrolSpoofTries` — hai con số này
**buộc phải reset cùng lúc**. Màn đếm dồn cả lượt trong khi pipeline đếm từng mẫu thì người thật
bị đá ra oan: rải ba lần từ chối qua ba mẫu là đủ hỏng, mà BPCER đo được ở `live_min` 750‰ là
1,75% nên chuyện ấy xảy ra thật trong ánh sáng xấu. Ngược lại màn đếm rộng hơn pipeline thì
pipeline bỏ cuộc trước, màn đứng đợi hết hạn 15 s rồi mới báo — một khoảng treo không lý do. Cả
hai vì thế reset ở đầu **mỗi mẫu**, và dòng "lần n/3" trên kính đếm đúng số lần của mẫu đang lấy.

**Đăng ký hỏng giữa chừng phải dọn sạch dấu vết.** Mẫu nào đậu là `keep()` ghi vào bảng **trong
RAM**; bảng chỉ xuống flash một lần, khi `ui_task` thấy đủ ba mẫu (`svc_facedb_persist`). Ghi từng
mẫu là ba lần ghi 576 KB cho một người, và mất điện giữa phiên thì để lại trên flash đúng cái nửa
người mà đoạn này cấm; giữ trong RAM thì mất điện chỉ mất phiên đang lấy. Nhưng khi màn bỏ cuộc,
những mẫu đã giữ **vẫn nằm trong bảng**: bảng có một người mang `employee_id` thật,
chỉ một template, **nhận diện được**, trong khi người vận hành vừa đọc "Chưa lấy được mẫu" và tin
là không có gì xảy ra. Một người chỉ có mẫu chính diện sẽ trượt ngay khi hơi nghiêng mặt, và
không ai hiểu vì sao — lỗi âm thầm tệ hơn việc phải đăng ký lại.

Nhưng xoá thẳng cũng phí: công lấy mẫu đã bỏ ra rồi, và cái hỏng thường chỉ là ánh sáng hay tư
thế của **một** mẫu. Nên màn hỏng đưa ra **hai nút**, người vận hành chọn:

| Nút | Việc |
|---|---|
| **Thử lại** | Lấy lại từ mẫu đầu, **giữ nguyên `employee_id` và tên**. `FaceDb::enroll` thay thế theo cặp `(employee_id, template_idx)` nên ba mẫu mới đè lên ba mẫu cũ, không đẻ bản ghi thừa. Màn không rời đi nên `main` vẫn giữ mã người ấy |
| **Thoát** | Rời về `Menu`. `main` **xoá dải mẫu của phiên dở dang** rồi `svc_facedb_persist`, nên mẫu cũ của một lần chụp lại vẫn nhận (§7.5) |

`main` xoá khi thấy màn đã rời mà chưa đủ ba mẫu.

**Đăng ký không được đẻ ra một lần chấm công.** Ngay sau mẫu đầu, máy nhận ra người đang đứng đó và `svc_vision` bắn `MATCH` như mọi khi — `svc_attendance` mở cửa, ghi bản ghi, màn hiện "Đã chấm công" giữa lúc người ta đang quay mặt sang trái. Thấy trên board 13/09. Nên `ai_task` **không đẩy kết quả vào `q_result`** khi màn `Capture` đang mở: khung vẫn chạy đủ ba model để lấy mẫu, chỉ có đường nghiệp vụ là im. Câu xác nhận của việc thêm người do chính `CaptureScreen` nói, không mượn thẻ chấm công của màn `Scan`.

**Lá chắn ấy dài đúng bằng thời gian màn mở, và không dài hơn.** Đóng màn lấy mẫu ra thì người
vừa đăng ký, nếu còn đứng đó, sẽ được chấm công ngay — và **đó là đúng**: họ đang có mặt ở máy
thật, bản ghi sinh ra là bản ghi thật. Cái §4.5.5h.2 cấm là chuyện khác hẳn: thẻ "Đã chấm công"
nhảy ra **giữa lúc người ta đang quay mặt lấy mẫu thứ hai**, tức trong lòng một việc chưa xong.

Hai cách chặn dài hơn thế đã thử trên board và **cả hai đều hỏng nặng hơn cái chúng chữa**. Một
cái chốt toàn cục trong `ai_task` chờ `NO_FACE` thì không bao giờ mở, vì bộ dò bám một vật trong
phòng suốt 80 giây không nhả — **cả kiosk mất khả năng chấm công** tới khi khởi động lại. Đánh
dấu người mới là "vừa được phục vụ" để đòi một lần *đến* mới thì nhẹ hơn nhưng vẫn sai: người ta
đứng nguyên tại chỗ nên lần *đến* ấy không tới, màn kẹt ở "Đang nhận diện..." cho hết cửa sổ
`dedup_min`. Bài học chung: **đừng bắt người dùng làm một việc họ không có lý do gì để biết là
phải làm.**

##### h.1) Màn `Scan` — khung ngắm là thứ sửa lỗi "đứng xa không chấm được"

Máy chấm công thương mại (ZKTeco SpeedFace, Hikvision MinMoe) đều để một **khung ngắm đứng yên
giữa màn** và bảo người dùng đưa mặt vào đó ở 30–50 cm. Đó không phải trang trí: nó là cách duy
nhất nói cho người đứng trước máy biết **đứng đâu thì máy làm việc được**, và kiosk này đang
thiếu đúng chỗ ấy — `vision.face_min_px` từ chối mọi khuôn mặt nhỏ hơn mà **không nói gì**, nên
người đứng xa chỉ thấy máy im.

Khung ngắm vì thế vẽ theo **chính cổng ấy quy ra pixel panel**, không phải bằng mắt. Ba con số
nối nhau: đường preview lấy dải giữa 213 cột của khung 480 rồi kéo lên 320, tức hệ số **1,502**;
cổng `face_min_px` = **100 px khung** (§4.5.5d) tức **150 px panel**; và người ta lấp khung ngắm
bằng **cả cái đầu** chứ không bằng hộp mặt, mà tỷ lệ đầu trên mặt đo được là **1,48** (§4.5.5d).
Khung ngắm vì thế **240 × 296 px panel**, đặt giữa, mép trên cách đỉnh 96 px: đầu lấp kín nó cho
hộp mặt 240 / 1,48 ≈ **162 px panel = 108 px khung**, dư 8 px trên cổng. Ai lấp đầy khung thì
chắc chắn qua cổng, và đó là một lời hứa đo được chứ không phải một gợi ý.

**Khung ngắm thay luôn hộp bám mặt.** Hộp vẽ theo đầu ra detect phải bám một khuôn mặt đang đi lại
bằng một bộ so vân sáng chạy mỗi khung, và đo trên board 13/09 nó tốn **~2 fps** mà vẫn trượt khi
người quay nhanh. Khung ngắm **đứng yên** thì không có gì để trượt, không tốn phép tính nào, và nói
được nhiều hơn: hộp bám chỉ nói "máy thấy anh", khung ngắm nói "đứng vào đây thì máy làm việc được".
`BoxTracker` vì thế **ra khỏi đường vẽ**; mã giữ lại trong cây cho luồng nào cần bám thật (ví dụ
nhiều người cùng khung ở E10-T7). Bộ bám ấy so một mẫu độ sáng 16×16 điểm, lấy cách nhau 2 px
khung, dưới tâm hộp với cửa sổ ±64 px khung quanh chỗ cũ, theo lưới thô rồi tinh — 307 phép so
mỗi khung, mỗi phép bỏ dở ngay khi
tổng sai đã vượt chỗ tốt nhất. Nối vào `cam_task` nó kéo preview **13,2 → 9,5 fps** ở profile `dev`;
bỏ dở sớm đưa về 11,2–12,9 fps, vẫn là cái giá không đáng cho một hộp chỉ nói "máy thấy anh". Test
app `tracker` giữ nó chạy được trên khung tổng hợp.

Các trạng thái của khung, màu là thông tin chứ không phải trang trí:

| Máy đang | Khung | Dòng nhắc dưới khung |
|---|---|---|
| chờ, không thấy ai | trắng | `Đưa khuôn mặt vào khung` |
| thấy mặt nhưng chưa vào khung (dưới `guide_min`), hoặc đã rời khung (dưới nửa `guide_min`) | hổ phách | `Đưa khuôn mặt vào khung` |
| trong khung nhưng nhỏ hơn cổng | hổ phách | `Lại gần hơn` |
| trong khung nhưng ô 1,0× tràn khung camera — gần như chỉ khi đứng quá gần | hổ phách | `Lùi lại một chút` |
| mặt qua cổng, pipeline đang làm việc | xanh dương | `Đang nhận diện...` |
| xong, đạt | xanh lá | thẻ dấu tích + tên + `Đã chấm công` ở dải dưới |
| xong, lượt đến này đã chấm rồi | xanh lá | không gì: không thẻ, không mở cửa, không tiếng |
| xong, từ chối | hổ phách | một dòng chữ ở dải dưới, **giữ cho tới khi mặt ấy rời khung hoặc pipeline bắt sang người khác** |
| đã khởi động lại pipeline một lần mà mặt ấy vẫn chưa có câu trả lời | hổ phách | `Máy bận, thử lại sau`, giữ tới khi có câu trả lời hoặc mặt vắng quá 2 s |
| bộ model không nạp được (`AI_READY` không lên) | không vẽ | không có; dải vé nói `Máy chưa nhận diện được, báo quản trị` |

**Máy chưa có vé thì nói ra, ở khoảng giữa thanh trên và khung ngắm.** Trong lúc xin vé (§7.3
bước 3), màn quét mang hai dòng hổ phách: `Chờ duyệt · kiosk-a1b2c3d4e5f6`, đúng chuỗi admin
thấy trên dashboard, và dưới nó là `Mã nhận máy 482 913` ở cỡ chữ lớn hơn, vì đó là thứ người ta
phải chép. Máy chủ từ chối token lô thì dòng ấy đổi sang
`Máy chủ không nhận firmware này`; bản dựng không mang token lô thì là
`Firmware này chưa có mã lô`, vì một máy im lặng không nối được là máy không ai biết phải sửa gì.
Lời xin không tới được máy chủ thì dòng ấy là `Chưa nối được máy chủ` và **mã nhận máy ẩn đi**:
server chưa chắc đã nhận mã ấy, và một mã server chưa có là mã không ai duyệt được. Có vé là dòng
biến mất, trong khoảng một nhịp hỏi sau lúc admin bấm duyệt (§7.3 bước 3). Nó không chen vào khung ngắm, không
chen dòng nhắc dưới khung, và không chặn chấm công: bản ghi vẫn xếp hàng như lúc mất mạng. Dòng
này nói về **cái máy**, không nói về người đứng trước nó, nên nó đi riêng một đường vào
`ui_kiosk` (`ui_kiosk_set_ticket()`), không đi qua kênh trạng thái của pipeline.

**Máy không nhận diện được thì nói ra trước mọi dòng khác.** Gói model không nạp được, bảng mặt hay
pipeline không lên thì `AI_READY` không bao giờ được giương và `ai_task` không chạy (§7.7); khung
ngắm vẫn mời đưa mặt vào là mời người ta đứng trước một cái máy không ai trả lời. `main` báo trạng
thái ấy cho `ui_kiosk` một lần lúc khởi động (`ui_kiosk_set_recognition`). Khi đó dải vé nói `Máy
chưa nhận diện được, báo quản trị`, khung ngắm và dòng nhắc không vẽ, mã nhận máy nếu đang chờ duyệt
vẫn hiện dưới dòng ấy, `Capture` từ chối ngay khi mở kèm đúng lý do đó, và trang `Device` thay dòng
*Mặt nhỏ nhất* bằng dòng *Nhận diện* mang mã lỗi nạp model.

**Màn hình không tự đoán, nó chỉ vẽ điều `svc_vision` nói.** Các trạng thái trên là các cổng của
pipeline (§4.5.5d): không có mặt, mặt chưa vào khung ngắm, mặt dưới `face_min_px`, ô 1,0×
tràn khung, qua cổng. `main` dịch
sang `ui_kiosk_stage_t`, `ui_kiosk` vẽ.

**Trạng thái đi theo đường nhanh, phán quyết đi theo đường chậm — hai kênh, không gộp.** Cổng thứ
tư, "qua cổng, đang chạy model", **không thể** đi bằng `svc_vision_kind_t` như ba cổng kia. Hai lẽ,
cả hai đều đo được. Thứ nhất, `svc_vision_step()` **chặn 1,5 giây** để chạy spoof rồi recog, mà
`main` chỉ đọc `kind` sau khi step trả về: người báo tin đang bận làm đúng cái việc cần báo, nên
câu "Đang nhận diện..." chỉ tới nơi khi việc đã xong. Thứ hai, lúc ấy phán quyết cũng vừa tới, mà
§4.5.5h.1 lại tắt mọi hướng dẫn từ lúc có bất kỳ phán quyết nào — câu vừa bật đã bị chính phán
quyết dập. Đo trên board 18/09: **gần như không bao giờ thấy "Đang nhận diện..."**, màn nhảy thẳng
từ "Lại gần hơn" sang kết quả.

Nên cổng thứ tư đi bằng **bộ quan sát** của §4.5.5d — thứ vốn đã bắn ngay sau detect và trước hai
model chậm, chính là lý do nó tồn tại. `VisionPipeline` chấm bốn phép kiểm hình học (có mặt,
mặt trong khung ngắm, `face_min_px`, ô 1,0× lọt khung) **trước** khi gọi bộ quan sát, rồi gửi kết quả kèm danh sách hộp.
`main` dịch nó sang `ui_kiosk_stage_t`; `svc_vision_kind_t` giữ đúng vai trò phán quyết nghiệp vụ
cho `svc_attendance`. Không tốn thêm một mili giây nào: ba phép kiểm ấy là số học thuần, và chúng
vốn đã chạy ngay sau đó. Bản 13/09 từng để màn tự so hộp mặt với
khung ngắm và báo `Đang nhận diện...` cho một khuôn mặt pipeline đang từ chối vì tràn khung — hai
câu trả lời cho một câu hỏi, và câu của màn sai. Khung ngắm vì thế là **hình vẽ tĩnh** quy từ cổng
`face_min_px` ra pixel panel; phép kiểm "mặt có trong khung không" chạy ở `svc_vision` (§4.5.5d) trên
chính hình chữ nhật ấy quy ra pixel khung camera, nên màn vẫn chỉ chép lại điều pipeline nói.

**Bản đồ phủ mang chỉ số bảng màu cộng độ phủ, không mang màu.** Mỗi ô là một byte chia đôi:
4 bit thấp là chỉ số trong bảng màu dùng chung (0 = để lọt video), 4 bit cao là **độ phủ** 0–15.
`drv_lcd` tra `palette[idx]` rồi trộn theo độ phủ với cái đang nằm dưới. Ba điều đi ra từ cách
chia ấy. Thứ nhất, vòng gom dải đổi từ chuỗi bốn phép so sang **một phép tra bảng**, nên nó
*nhanh hơn* bảng bốn màu cứng chứ không đắt hơn. Thứ hai, số màu thôi bị trần bốn: bảng hiện
khai nền, mặt nổi, đường kẻ, mực, mực mờ, nhấn, đạt, cảnh báo, nguy hiểm và viền — đủ để một
màn hình có **nền và thẻ nổi** thay vì chỉ có nét vẽ trên video. Thứ ba, chữ **khử được răng
cưa**: bảng glyph 4bpp đưa thẳng độ phủ vào 4 bit cao.

Độ phủ 15 là đặc hoàn toàn và đi đường tắt không trộn; chỉ viền glyph mới trộn thật. Phần trong
nét chữ và mọi mảng đặc vì thế vẫn chỉ tốn một phép tra, và phép trộn RGB565 chỉ chạy trên
đúng những pixel ở rìa.

**Đỏ có mặt, và chỉ cho một việc.** Quên một mạng Wi-Fi là thao tác duy nhất trên máy không lùi
được — mật khẩu đi cùng nó — nên nút ấy là chỗ duy nhất dùng màu nguy hiểm. Từ chối chấm công, lỗi
cập nhật hay sai mật khẩu Wi-Fi đều nói bằng hổ phách cộng câu chữ: người bị từ chối oan không đáng
bị màn hình quát bằng màu đỏ (§4.5.5d, `kUnknownTries`).

**Đã trả lời rồi thì thôi hướng dẫn.** Mọi câu nhắc căn khung — `Đang nhận diện...`, `Lại gần
hơn`, `Lùi lại một chút` — đều tắt từ lúc có **bất kỳ** phán quyết nào, đạt hay từ chối, cho tới
khi **khuôn mặt ấy rời khung** hoặc pipeline bắt sang người khác (`Detecting`). Lý do như nhau:
§4.5.5d không xác thực lại một track đã khớp, và một track bị từ chối chỉ được thử lại theo nhịp
`kRetryDetects` của pipeline, nên bảo người ta "đang nhận diện" giữa hai lần thử là nói sai.

**Và luật ấy chỉ được thi hành ở một nơi: `svc_vision`.** Câu "đang nhận diện" là lời khẳng định
rằng có model đang chạy, mà chỉ pipeline biết điều đó. Cho màn hình tự suy ra từ việc *nó đã
nhận được phán quyết hay chưa* là dựng **nguồn sự thật thứ hai** cho cùng một sự kiện, và hai
nguồn thì sẽ lệch: pipeline đóng sổ một track bằng `matched_`, còn màn hình chỉ biết đóng sổ khi
có phán quyết **đi tới được nó**. Phán quyết ấy đi qua máy trạng thái chấm công, mà máy trạng
thái có quyền không đổi trạng thái — chống chấm trùng là đúng một ca như vậy. Khi đó pipeline đã
thôi nhìn khuôn mặt ấy trong khi màn hình vẫn nói nó đang nhìn, **và không có gì gỡ ra được**.

Nên bảng trạng thái mang thêm một giá trị: **`FACE_SETTLED`** — có mặt trong khung, và máy **đã
trả lời** nó. Bất biến đi kèm: **`FACE_OK` chỉ được báo khi pipeline còn nợ track này một câu trả
lời** — `may_verify()` cho đi tiếp, hoặc track chưa ra phán quyết nào. Vế sau là ca `kUnknownTries`
và `kSpoofTries` của §4.5.5d: lần thử dưới `match_min` hay dưới `live_min` chưa tới trần không phải phán quyết, pipeline chờ `kRetryDetects` lần
detect rồi thử lại, và nói `FACE_SETTLED` trong lúc chờ ấy là để `Đang nhận diện...` tắt rồi bật
lại trước mặt một nhân viên thật. Câu ấy vẫn không treo được: mỗi lần thử không kết luận tiến một trong hai bộ đếm có trần, nên chậm nhất lần thử thứ tư ra `MATCH`,
`SPOOF` hoặc `UNKNOWN`, trừ khi model hay bảng không trả lời, và ca ấy có trần
`kWorkingCeilingMs` của màn. Đã có câu trả lời mà chưa tới lượt thử lại thì pipeline nói
`FACE_SETTLED`, và màn im — không hướng dẫn, không khẳng định. Màn không suy luận gì về việc máy
có đang làm hay không; nó chỉ chép lại.

**Chỉ phán quyết về một khuôn mặt mới được sửa lời trên dải dưới.** `NO_FACE`, `FACE_SMALL`,
`FACE_OFF_GUIDE`, `FACE_OUT_OF_FRAME` **không phải phán quyết** — chúng là hướng dẫn căn khung và
đã có kênh riêng là `ui_kiosk_stage_t`. Để chúng ghi đè thì lý do từ chối **tự xuống cấp thành câu
mơ hồ**: giơ ảnh giả cho máy nói "Ảnh giả, mời thử lại", rút ảnh ra là pipeline bắn `NO_FACE`,
và câu đúng bị thay bằng "Chưa nhận được, thử lại" — một câu không nói gì. Nên `main` chỉ vẽ theo
câu trả lời của `svc_attendance_on_vision()` (§4.5.5f), mà chỉ `MATCH`, `UNKNOWN`, `SPOOF` mới có
câu trả lời khác `NOTHING`. `APP_UI_DENIED` chỉ còn cho một `MATCH` bị quyết định 2 của §4.5.5f
từ chối: cửa đóng thì thẻ "Đã chấm công" là nói dối.

**"Người khác" phải đi từ pipeline sang màn bằng một con số, không suy ra được từ một cờ.** Màn
chỉ nhận một `bool` "có mặt hay không", nên nó **không phân biệt được** khuôn mặt cũ còn đứng đó
với một khuôn mặt mới vừa thay chỗ. Hậu quả đo được: sau một lượt `SPOOF`, máy trạng thái hết
`Denied` 2 s cộng `Cooldown` 1,5 s rồi về `Idle`, nhưng dòng "Ảnh giả, mời thử lại" **vẫn nằm
nguyên trên kính chừng nào còn bất kỳ khuôn mặt nào trong khung** — kể cả mặt người kế tiếp, vốn
chưa hề bị từ chối. Nó chỉ chịu biến mất khi camera không thấy ai, mà ở kiosk thì người sau
thường bước vào trước khi người trước ra khỏi khung. Cộng thêm `kRetryDetects` = 3 lượt dò mà
người sau phải chờ khi họ đứng trùng chỗ người trước (IoU ≥ 0,5 là cùng một track, §4.5.5d), tổng
cộng khoảng 2,5 giây người mới đứng nhìn lời từ chối của người cũ.

`VisionPipeline` vì thế đánh **số hiệu track**, tăng đúng mỗi lần `follow()` mở một track mới, và
gửi kèm danh sách hộp mặt cho người quan sát. Phán quyết mang cùng con số ấy
(`svc_vision_result_t.track` → `ui_kiosk_verdict_t.track`), và màn so track đang thấy với **track
phán quyết nói về**, không với track đang thấy lúc phán quyết tới nơi. So theo cái sau là người
vừa bước vào **thừa kế** lời từ chối hay khung xanh của người cũ chừng nào họ còn đứng đó. Màn
`Scan` giữ dòng từ chối (hay khung xanh sau khi thẻ hết giờ) chừng nào track đang thấy còn là
track của nó, và xoá ngay khi nó đổi. Giữ nguyên được cả hai điều đang đúng: cùng một khuôn mặt thì lời
từ chối không nhấp nháy theo nhịp thử lại, còn người khác bước vào thì màn sạch ngay. Không đụng
tới `kRetryDetects`, tức không nới một chút nào cho ảnh giả giơ lì. Đo
trên board 14/09 khi chốt này chỉ áp cho câu đầu và chỉ cho phán quyết đạt: chấm xong đứng yên
thì màn nhảy sang câu căn khung ngay khi thẻ hết giờ; giơ ảnh giả đứng yên thì `Ảnh giả, mời
thử lại` và `Đang nhận diện...` **đảo nhau mỗi ~2 giây** theo nhịp thử lại (18/09). Vì thế dòng từ
chối **giữ trên kính khi khuôn mặt còn đó**, chỉ hạ khi mặt rời khung, khi có phán quyết mới, hay
khi máy bắt sang người khác; thẻ đạt giữ đồng hồ riêng 1,5 s để một khuôn mặt đã chấm đứng yên
không ghim thẻ mãi.

**Thẻ đạt và dòng từ chối nhường chỗ theo hai luật khác nhau**, vì track đổi sau mỗi loại có
nghĩa ngược nhau:

| Trên kính | Track đổi | Vì sao |
|---|---|---|
| thẻ đạt | **đứng đủ 1,5 s**; chỉ `Detecting` hay phán quyết kế tiếp thay nó | người vừa được cấp cử động ngay, track mới mở ở lần detect kế tiếp. Hạ thẻ theo track thì đo trên board 24/09 thẻ chỉ đứng ~0,1–0,3 s rồi nhường cho `Đang nhận diện...`, trong khi lần xác thực lại chỉ ra `ALREADY` |
| dòng từ chối | **hạ ngay**, khuôn mặt mới có hướng dẫn của mình | track mới sau một ảnh giả thường là ảnh vừa rút ra và mặt thật đưa vào. Giữ dòng theo đồng hồ thì đo trên board 24/09, hai lần chuyển giả → thật, `Ảnh giả, mời thử lại` đè suốt 0,7–0,8 s máy kiểm mặt thật và `Đang nhận diện...` không hiện lần nào: mỗi lần thử lại trên ảnh giả gia hạn đồng hồ, nên nó luôn còn chạy lúc mặt thật tới |

Không còn ai trước máy thì cả hai chạy hết đồng hồ của mình. Cái giá của luật thẻ là người sau
bước vào trong 1,5 s ấy nhìn thẻ của người trước cho tới khi phán quyết của chính họ tới — không
bao giờ lâu hơn, vì hết đồng hồ thì chỉ track của phán quyết còn được giữ.

**Câu chữ phải đọc được.** `svc_vision` đổi ý mỗi bước, nhanh hơn mắt, nên một câu nhắc giữ tối
thiểu **700 ms** trước khi câu khác thay; riêng "mất mặt" là tin ngay lập tức.

Ba thứ còn lại trên `Scan`: **thanh trên** mang giờ và dấu Wi-Fi. Giờ hiện `--:--` cho tới khi NTP,
RTC hay máy chủ đã đặt đồng hồ (`sys_time_trusted()`): đồng hồ chưa ai đặt đọc ra giờ của năm 1970,
và một giờ sai thì tệ hơn không có giờ. Vạch sóng nói máy bắt được mạng, còn một dấu chấm than nhỏ
cạnh nó nói broker chưa nối, như điện thoại báo Wi-Fi không có internet, vì sóng đầy không có nghĩa
là máy chủ đang nghe. Nút **ba gạch** góc phải mở `Menu` — ba hình chữ nhật vẽ thẳng, vì bảng glyph
chỉ có ASCII và tiếng Việt nên một ký tự như `≡` sẽ ra ô trống. **Dải dưới** mang kết quả
(§4.5.5h). Không có gì che mặt người đang đứng — mọi thứ nằm ở mép.

**Thẻ kết quả tắt khi *người tiếp theo được phục vụ*, không phải khi hết một đồng hồ.** Kiosk
đặt ở cửa thì phía sau luôn có người chờ, và lúc thẻ của người trước còn trên kính là lúc người
sau đứng nhìn kết quả không phải của mình. Hai sự kiện nói máy đang phục vụ người khác: trạng
thái **`Detecting`**, và **phán quyết của chính người ấy**. Cả hai thay thẻ cũ; `Detecting` còn mở
lại phần hướng dẫn cho người mới. Đồng hồ `kShowMs` = 1,5 s là trần cho mọi trường hợp còn lại,
và hết nó thì người mới có hướng dẫn của mình (đoạn trên). Cùng một câu về cùng một
track đến lại **trong lúc nó còn đang hiện** thì chỉ gia hạn đồng hồ chứ không dựng lại. Một cửa
sổ im lặng chặn câu lặp thì không dùng được: dài hơn thời gian hiện chữ là nó đẻ ra đúng cái nó
định chặn, `Chưa có trong hệ thống` sáng, tắt trong lúc máy vẫn đang từ chối, rồi sáng lại. Câu
chữ vì thế đứng yên suốt thời gian người ta còn bị từ chối, và tắt 1,5 s sau khi họ đi.

Đồng hồ ấy đếm lùi theo **thời gian thật**, đo bằng `esp_timer` giữa hai nhịp `ui_task`, nên mỗi bước
dài ngắn khác nhau và phép kiểm phải là "đã qua 0" chứ không phải "bằng 0". Mọi hẹn giờ của màn đều
đếm như vậy, không đếm số nhịp `ui_task` xin: một vòng lặp bị kéo dài thì thẻ 1,5 s vẫn đứng 1,5 s,
và lời đếm ngược trên màn `Update` vẫn khớp đồng hồ trên tay.

**Thẻ là lời duy nhất nói máy vừa nhận ra ai, nên tên được hai dòng.** Tên đi bằng chữ thân 20 px
trên tối đa hai dòng, ngắt ở khoảng trắng cuối cùng còn lọt, rồi mới cắt bằng `…`; một dòng 24 px
chỉ chứa khoảng 12 ký tự, tức phần lớn tên người Việt đủ họ và tên sẽ bị cắt. Tên từ máy chủ dài
tới 64 ký tự còn bản ghi trên máy giữ 31 byte, nên lúc nhận `main` cắt đúng ranh giới ký tự UTF-8
và thêm `…` thay vì để lại nửa chữ.

##### h.2) Màn `Capture` — đăng ký lấy nhiều mẫu, có vạch tiến trình

Máy thương mại lấy nhiều mẫu và hiện vạch phần trăm; người dùng biết còn phải đứng bao lâu.
`Capture` lấy **3 mẫu cách nhau ≥ 400 ms** (chính diện, hơi nghiêng trái, hơi nghiêng phải),
mỗi mẫu là một `template_idx`, và vẽ ba vạch sáng dần. Người đang quay đầu không đọc được kính,
nên màn này nói (§6.2.8): mỗi mẫu giữ được thì câu nhắc của mẫu kế được đọc lên ngay, và lưu
xong thì nói "Đã lưu khuôn mặt". Câu nhắc đổi theo mẫu đang chờ, và tên
người đang được chụp nằm ở thanh trên suốt màn, để mặt không thể rơi vào tên người khác.
Bỏ dở giữa chừng thì những mẫu đã lấy **bị xoá**, vì một người chỉ có mẫu chính diện sẽ nhận
kém ở mọi tư thế khác và đó là lỗi khó truy sau này.

**Hai lượt quay đo từ chính hướng nhìn thẳng của người ấy, không đo từ số 0.** `yaw_of()` chiếu
độ lệch mũi lên trục hai mắt, nên số 0 của nó là "mũi nằm giữa hai mắt theo trục ấy" chứ không
phải "người này đang nhìn vào ống kính". Mặt không cân, camera gá hơi chéo, hay đầu hơi nghiêng
đều đẩy mốc đi. Đo 19/09 trên board, ba khung có nhãn "đang nhìn thẳng ống kính": **−0,01 ·
+0,10 · +0,10**, trung bình **+0,063**, trong khi `kFrontalYaw` = 0,10.

Ba khung ấy nói hai điều, và cả hai đều lớn so với `kTurnYaw` = 0,20: **mốc lệch ~+0,06** và
**nhiễu từng lần detect cỡ ±0,05**. Lệch mốc làm một bên quay phải đi xa hơn bên kia — xin
`yaw ≤ −0,20` là đi **0,27**, xin `yaw ≥ +0,20` là đi **0,13**. Nhiễu thì làm mọi phép so trên
một lần detect đơn lẻ thành tung đồng xu, **kể cả phép đo mốc**: lấy mốc bằng đúng một khung là
đổi một thiên lệch cố định lấy một thiên lệch ngẫu nhiên, lần này lệch trái, lần sau lệch phải.

Nên `Capture` dựng mốc bằng **trung bình**. Mọi lần detect trong suốt mẫu chính diện có
`|yaw| < kTurnYaw` đều cộng vào, `origin()` là trung bình cộng ấy. Dải ±0,20 rộng hơn hẳn phân
bố của một người đang nhìn thẳng nên không cắt cụt mẫu — cắt cụt ở ±`kFrontalYaw` mới là thứ kéo
trung bình lệch xuống — mà vẫn loại được một cú quay thật. Và mỗi lần detect đi qua một phép
**bỏ phiếu trung vị trên ba giá trị gần nhất** trước khi tới bất kỳ cổng nào, để một landmark
nhảy một khung không tự mình mở được cổng tư thế. `posed`, `gauge` và cửa sổ gửi xuống
`svc_vision_enrol_next` đều đọc giá trị đã lọc và tính trên `yaw − origin()`.

Cửa sổ của **mẫu chính diện** cũng đặt quanh mốc ấy — `origin() ± kFrontalYaw` — chứ không quanh
số 0. Màn hình đã chốt người này đang nhìn thẳng; việc của pipeline chỉ là bắt đúng khung đó, mà
đưa nó một dải hẹp bằng đúng cổng của màn hình thì riêng nhiễu đã đủ làm rơi hết khung và mẫu
không bao giờ được lấy. Mốc sống qua cả ba mẫu và chỉ xoá khi **Thử lại**.

Cách này đúng kể cả khi mốc bằng 0: nó khử lệch của từng khuôn mặt và của từng lần gá camera,
chứ không phải đi bù một con số đo được một lần. Giới hạn còn lại đã biết: cổng chính diện vẫn
là một dải tuyệt đối `|yaw| < kFrontalYaw`, nên một người có độ lệch tự nhiên vượt 0,10 sẽ không
qua nổi mẫu đầu. Chưa gặp trên board, nhưng người đo 19/09 đã nằm sát vạch.

**Câu nhắc tư thế phải là điều kiện, không phải lời đề nghị.** Chỉ đổi chữ rồi lấy **khung
verified kế tiếp bất kỳ**, cách nhau tối thiểu 400 ms, thì không có phép so nào kiểm mặt có
quay hay không: đứng yên nhìn thẳng suốt cả ba lượt vẫn lấy đủ 3 mẫu và vẫn báo "Đã thêm",
mà thứ ghi xuống flash là **ba mẫu chính diện gần trùng nhau**. Đó đúng là lỗi đoạn trên
mô tả, chỉ khác là nó đến qua đường chạy trọn vẹn chứ không qua đường huỷ giữa chừng.

**Đo góc quay ngang bằng chính 5 điểm mốc YuNet đã trả.** Không thêm model, không thêm phép
chạy: chiếu vectơ *mũi − trung điểm hai mắt* lên **trục hai mắt**, chia cho bình phương độ dài
trục ấy. Chọn phép chiếu chứ không lấy lệch ngang thuần, vì phép chiếu **không đổi khi đầu
nghiêng** — nghiêng đầu mà bị đọc thành quay là kiểu sai làm người dùng phát điên.

**Bẫy dấu.** `hmirror` = 1 (§2.1) nên khung đã lật gương trước khi tới cả
model lẫn UI, vì thế dấu **không suy ra bằng lập luận mà phải đo**. Lập luận cho ra
`+1` cho "trái"; phép đo trên board 14/09 cho thấy **ngược lại**:

| Tư thế | min | trung vị | max |
|---|---|---|---|
| Nhìn thẳng | −0,035 | −0,017 | +0,051 |
| **Quay trái** | −0,532 | **−0,445** | −0,041 |
| **Quay phải** | +0,442 | **+0,613** | +0,692 |

Khoảng trống giữa hai nhóm rất rộng, nên ngưỡng đặt **rộng rãi về phía dễ**: chính diện trong
**±0,10** (đo được ±0,05) và coi là đã quay khi vượt **0,20** (đo được ≥ 0,44, tức chưa tới một
nửa). Chọn thế vì lỗi đắt ở đây là *quay đúng mà máy không nhận*, chứ không phải nhận hơi dễ.

Cách đo lại nếu đổi camera hoặc đổi `hmirror`: ghi log giá trị này ở `on_seen`, giữ một tư thế
25 giây cho mỗi chiều — nhịp `on_seen` bằng nhịp bước pipeline nên một tư thế thoáng qua chỉ cho
vài mẫu và không đủ kết luận.

**Bốn luật giữ cho nó không thành cực hình.** Đây là phần quyết định việc này *xịn* hay *ức
chế*:

1. **Phản hồi sống, không phải đúng/sai.** Một vạch chỉ hướng đầy dần theo góc quay hiện tại,
   nằm trong khe giữa khung ngắm và nút, rộng bằng dãy ba vạch mẫu: xanh dương khi đang quay, xanh
   lá khi góc đã đủ. Người dùng thấy nó nhúc nhích theo đầu mình thì biết máy đang nghe; đứng đoán
   xem đã đủ chưa mới là thứ gây ức chế.
2. **Giữ 300 ms mới tính.** Quét nhanh qua đúng góc sẽ lấy phải khung nhoè. Giữ một nhịp ngắn
   vừa tránh nhoè vừa làm thao tác có cảm giác dứt khoát.
3. **Có trễ ở ngưỡng nhận**, cùng lý do §4.5.5h.1: điểm mốc rung thì vạch sẽ giật quanh biên.
4. **Không bao giờ nhốt người dùng.** Quá **6 giây** chưa đạt thì lấy **khung quay nhiều nhất
   đã thấy** rồi đi tiếp, không báo gì. Một mẫu hơi thiếu góc vẫn hơn một người bị kẹt ở màn
   đăng ký. Luật này đứng trên ba luật kia.

**Không có câu nhắc quay nhầm bên.** Góc quay đọc từ landmark rung theo từng lần detect, mạnh
nhất khi đầu đang nghiêng, nên một ngưỡng "quay xa thêm về phía ngược lại" đủ nhạy để bắt một cú
quay sai cũng bắt luôn cái rung ấy: máy chen "Quay ngược lại" vào giữa mẫu nghiêng phải trong lúc
người ta đang quay đúng, kể cả khi ngưỡng đo từ chỗ mẫu ấy bắt đầu chứ không từ mốc nhìn thẳng.
Câu nhắc của mẫu đang chờ đã nói phía nào là đúng, vạch của luật 1 đứng yên khi quay sai, và
luật 4 không để ai kẹt lại.

Mẫu đầu cũng có điều kiện, ngược lại: **phải đủ chính diện**. Người bắt đầu ở tư thế đã quay mà
không bị chặn thì cả ba mẫu lại cùng một phía.

**Đăng ký thử chống giả trên mọi khung, nên một khung may mắn là đủ để lọt.** Lúc chấm công,
`may_verify()` chỉ mở đường xác thực **một lần cho mỗi vệt mặt**: `matched_` đóng nó lại, và một
phán quyết `SPOOF` phải đợi `kRetryDetects` lần dò nữa. Lúc đăng ký thì `enrol_id_ != 0` mở đường
ấy **trên mọi khung**, liên tục cho tới khi có một mẫu đậu. Bộ lọc chặn 95 % số khung đem thử vài
chục lần thì lọt gần như chắc chắn — đó là phép thử lặp, không phải model yếu, và nó biến lớp
chống giả mạnh nhất của hệ thành lớp yếu nhất đúng ở chỗ hậu quả nặng nhất.

Đo trên board 18/09: giơ ảnh giả trước màn đăng ký, máy từ chối một lúc rồi **vẫn ghi được một
mẫu**. Sau đó kẻ tấn công là người dùng hợp lệ và mọi lớp phía sau mất nghĩa.

Một chốt duy nhất: **`kEnrolSpoofTries` = 3**. Quá ba lần bị chấm giả trong một mẫu thì
`may_verify()` đóng đường xác thực cho tới hết mẫu, nên kẻ tấn công có đúng ba lượt chứ không phải
vô hạn, còn mặt thật đậu ngay lượt đầu và **không trả thêm một giây nào**. Chọn chặn số lượt thay
vì nâng riêng ngưỡng cho đăng ký, vì ngưỡng đã có nguồn duy nhất ở `vision.live_min` (§4.9) và
nâng nó sẽ kéo theo cả đường chấm công.

**Đã thử và loại: đòi nhiều khung liên tiếp vượt sàn.** Nghe hợp lý vì ảnh giả thỉnh thoảng vượt
còn mặt thật vượt liên tục, nhưng con số phải **nhân ra thời gian**: một khung xác thực đầy đủ mất
≈ 1,5 s (§4.5.5d), hạn mỗi mẫu là 15 s, và `follow()` đếm lại từ đầu mỗi khi hộp mặt lệch quá
IoU 0,5 — người đang quay đầu lấy mẫu 2 và 3 lệch liên tục. Đo trên board 18/09: chuỗi 5 khung
**không bao giờ xong**, chuỗi 2 khung vẫn treo ở mẫu quay. Bộ đếm lượt đủ dùng: ba lượt là quá ít
cho một phép thử lặp, và người vận hành thấy từng lượt trên màn (h.2 bên dưới).

Luật này đứng **trên** luật 4 của đoạn trên: hết giờ vì tư thế thì lấy khung quay nhiều nhất đã
thấy, nhưng hết giờ vì chống giả thì không lấy gì hết, kể cả khung tốt nhất đã thấy.

**Hai ngưỡng cho một tư thế: ngưỡng để bắt đầu và ngưỡng để giữ.** Màn hình chỉ xin mẫu khi góc
quay đã vượt **0,20** đúng phía và giữ 300 ms — đó là ngưỡng *bắt đầu*, và nó là của `ui_kiosk`.
Pipeline kiểm lại góc trên **đúng khung nó xác thực**, cách lúc xin tới 1,6 s, mà góc từ điểm mốc
nhiễu theo từng khung: cùng một cái đầu quay trái đo ra từ −0,041 tới −0,532 (bảng trên). Đặt cùng
0,20 cho phép kiểm lại là bắt một số nhiễu vượt ngưỡng lần nữa, và mỗi lần trượt tốn trọn một lượt
xác thực. Đo trên board 18/09: mẫu quay trái **năm lượt, 8 giây**, cả năm đều sống 0,98–0,99, bốn
lượt đầu bị chính phép kiểm góc gạt.

Nên ngưỡng *giữ* của pipeline chỉ hỏi một câu: mặt **còn ở đúng phía và chưa quay về chính diện**,
tức vượt dải ±0,10 (`kFrontalYaw`) về phía đã xin. Ai đã giữ 0,20 được 300 ms mà tụt về dưới 0,10
trong lượt kế là đã quay về nhìn thẳng thật, và khung đó **phải** bị gạt. Khi màn hình đã nới ngưỡng
bắt đầu xuống dưới 0,10 (luật 4, sau 6 giây) thì ngưỡng giữ theo xuống cùng, không thì màn xin một
tư thế mà pipeline không bao giờ chấp nhận.

**Đường đi của con số.** Góc quay tính ở `svc_vision`, nơi duy nhất biết ngữ nghĩa của điểm mốc,
rồi đi theo `svc_vision_box_t` ra ngoài — `main` chuyển tiếp cho `ui_kiosk` đúng như nó đang
chuyển hộp mặt, nên không có luật tầng nào bị phá (§4.5.4). `ui_kiosk` **chỉ vẽ**, không tự tính
tư thế từ toạ độ.

**Đăng ký đã đi qua cổng liveness, và đó là thứ tự bắt buộc.** `verify()` chấm liveness **trước**
`embed()`, nên một tấm ảnh giơ lên lúc đăng ký trả `SPOOF` và thoát sớm — không đường nào ghi
được mẫu vào bảng. Thứ tự ấy không được đảo: một mẫu giả nằm trong `svc_facedb` làm mọi lớp
chống giả phía sau thành vô nghĩa, vì từ đó trở đi kẻ tấn công là người dùng hợp lệ.

**Nhưng ảnh không có nhánh spoof thì đăng ký đang mở toang.** Khối kiểm nằm sau
`liveness_.available()`, nên `models_0` thiếu nhánh spoof là cả khối bị bỏ qua. Bên chấm công có
`attend.allow_no_spoof` và **mặc định từ chối** (quyết định 2 ở §4.5.5f); bên đăng ký không có
cổng tương đương, tức cùng một hoàn cảnh mà cửa thì khoá còn bảng mặt thì ai ghi cũng được.
**Dùng lại đúng khoá ấy, không đẻ khoá mới** (§4.9): nó trả lời đúng một câu — *kiosk này có
được phép hành động khi không có câu trả lời liveness không* — và mở cửa hay ghi mẫu đều là hành
động ấy. Cổng đặt ở **`main`**, nơi đã cầm chính sách và đã làm cầu nối giữa `ui_kiosk` và
`svc_vision`, nên `svc_vision` không phải biết một ngưỡng nghiệp vụ nào.

**Mẫu bị từ chối không được làm màn hình treo.** `Capture` hiện chỉ đi tiếp khi một mẫu **đậu**,
và bỏ qua hoàn toàn phán quyết đi kèm. Bị `SPOOF` liên tục thì màn đứng im **không giới hạn**,
không một dòng giải thích, lối ra duy nhất là nút "Huỷ". Hai luật:

- **Nói ra lý do, và mỗi lúc chỉ một câu.** `SPOOF`, `FACE_SMALL`, `FACE_OUT_OF_FRAME` dùng
  lại đúng chữ của §4.5.5h.1 chứ không đặt bộ chữ thứ hai. Thứ tự ưu tiên: **từ chối** > **căn
  khung** > **tư thế**. Một câu từ chối đang hiện thì câu nhắc tư thế và vạch chỉ hướng **ẩn đi**;
  "Ảnh giả" nằm trên "Quay nhẹ sang trái" là bảo người ta xoay tấm ảnh, và đó là thứ làm màn này
  trông ngớ ngẩn.
- **Từ chối đi theo đường riêng, có đếm.** Phán quyết chấm công đi qua bộ khử trùng của
  `ui_kiosk` (cùng một câu tới lần hai thì giữ chữ, không báo lại), nên lần từ chối thứ hai
  trở đi **không tới được** màn lấy mẫu — màn im trong khi pipeline vẫn đang từ chối. Vì thế
  `main` báo từ chối bằng `ui_kiosk_enrol_refused()`, đối xứng với `ui_kiosk_enrol_kept()`, và
  màn hiện **"Ảnh giả · lần 2/3"** để người vận hành biết còn mấy lượt.
- **Bỏ cuộc ngay khi hết lượt, không đợi đồng hồ.** Lần từ chối thứ `kEnrolSpoofTries` là màn
  chuyển sang thất bại **tức thì**: pipeline đã đóng đường xác thực ở đúng con số ấy, nên chờ thêm
  tới hạn 15 s là mười mấy giây đứng nhìn một câu nhắc tư thế vô nghĩa. Hạn 15 giây vẫn giữ cho
  trường hợp không có từ chối nào mà mẫu cũng không đậu (mặt rời khung, bảng không trả lời).
  Cả hai đường đều xoá những mẫu đã lấy đúng như đường huỷ, báo "Chưa lấy được mẫu" **kèm lý do
  gần nhất** ở dòng dưới — câu từ chối, câu sửa tư thế hay căn khung người ấy nhận sau cùng, hoặc
  `Không khung nào đạt` — rồi chờ người vận hành chọn **Thử lại** hay **Thoát**; khung ngắm và ba
  vạch mẫu thôi vẽ, vì không còn gì để nhắm. Chờ chạm chứ không hẹn giờ: câu báo lỗi mà tự biến
  mất thì người vận hành giơ ảnh giả bị chặn sẽ không biết vì sao và thử lại mãi, còn nút thì luôn
  có sẵn nên không ai bị nhốt. ⚠️ Khác hẳn luật 4 ở trên: hết giờ vì **tư thế** thì lấy khung tốt nhất đã
  thấy, còn hết giờ vì **liveness** thì **tuyệt đối không được lấy** — nhận đại một mẫu ở đây là
  tự tay ghi khuôn mặt giả vào bảng.

**Mã số là mã server giao, đi theo dòng người vận hành chọn.** `Enrol` chuyển sang `Capture`
đúng `employee_id` của dòng ấy, và cả ba mẫu mang mã đó. Không còn mã **0** nghĩa là "người chưa
có mã": `main` gặp một yêu cầu mang mã 0 thì **từ chối có báo**, không tự cấp. Cấp tại máy từng
có ở đây và đã hỏng hai lần. Lần đầu, "một hơn mã lớn nhất trong bảng" cho hai máy cùng một mã
(§7.5). Lần sau, mã ở dải riêng từ `0x80000000` trở lên không có chỗ ghi trên server.

**Yêu cầu bị chặn thì màn hỏng ngay, kèm lý do.** `main` không xin mẫu khi máy thiếu nhánh chống giả
mà `attend.allow_no_spoof` tắt, khi người ấy không có mã, hay khi `svc_vision` không nhận yêu cầu. Cả
ba báo thẳng cho màn lấy mẫu (`ui_kiosk_enrol_blocked`), và màn hỏng ngay với `Máy thiếu bước chống
giả`, `Máy chủ chưa cấp mã cho người này` hay `Máy chưa sẵn sàng, thử lại sau`, thay vì đứng `Giữ
nguyên` 15 giây rồi báo hỏng không lý do.

**Lấy xong không tự đi đâu cả: người vận hành xác nhận rồi mới rời màn.** Mẫu thứ ba đậu thì
`Capture` hiện tên vừa thêm và một nút **"Xác nhận"**, đứng yên chờ. Chạm nút mới rời, và rời về
**`Menu`** chứ không về `Scan`. Ba lý do, xếp theo sức nặng:

1. **Thêm người là thao tác của người vận hành, không phải của người đi chấm công.** Họ đang
   đứng tại máy và thường làm tiếp: thêm người nữa, hoặc mở `People` soi lại danh sách. Trả họ về
   màn nhận diện là bắt đi lại từ đầu qua `Menu` cho mỗi việc kế tiếp.
2. **Câu xác nhận không được biến mất theo đồng hồ.** Hẹn giờ rồi tự chuyển nghĩa là ai ngẩng lên
   muộn vài giây sẽ không bao giờ biết máy đã ghi tên gì, hay đã ghi chưa.
3. **Một lần chạm là một lần người thật xác nhận.** Đây là thao tác ghi vào bảng khuôn mặt, thứ
   mọi lớp chống giả phía sau dựa vào; kết thúc nó bằng một hành động có chủ ý rẻ hơn nhiều so với
   một bản ghi sai không ai để ý.

Đường **thất bại** cũng dừng lại chờ chạm, bằng hai nút **Thử lại** và **Thoát** và kèm lý do: nó
mang thông tin người vận hành cần để quyết định làm gì tiếp, mà một câu chạy qua trong hai giây thì
không mang được gì cả.

##### h.3) Màn `People` — chỉ đọc, chia trang

`People` liệt kê mỗi người máy đang giữ trên một dòng, tên ở trên và số mẫu ở dưới, chia trang bằng
đúng cặp nút của `Enrol` (E10-T24), để một cửa giữ vài chục người vẫn xem được hết. Nó trả lời đúng
một câu người vận hành hỏi ở máy: người này đã có mặt ở cửa này chưa, và đủ mẫu chưa. Dòng không mở
ra gì, và màn không có nút nào đổi bảng mặt: gỡ một người khỏi máy hay lấy lại mẫu của họ làm trên
dashboard, vì menu kiosk không khoá (§7.5).

Danh sách đi qua `main`, vì §4.5.4 luật 2 cấm `ui_kiosk` gọi `svc_facedb`: màn xin một trang,
`main` chép trang ấy từ bảng mặt rồi đưa xuống, còn `ui_kiosk` chỉ vẽ những gì nó được đưa.

```
components/ui_kiosk/
├── include/ui_kiosk.h                    # mặt tiền C: init · on_faces · on_verdict · on_touch · tick · overlay
├── priv_include/box_tracker.hpp          # BoxTracker: set(hộp, khung) · update(khung) · box()
├── priv_include/canvas.hpp               # Canvas: bản đồ phủ 1 byte/điểm, hình + chữ + vùng đã vẽ
├── priv_include/theme.hpp                # bảng màu · thang chữ · nấc giãn cách · phép xếp dọc
├── priv_include/widgets.hpp              # nút · dòng · thanh trượt · công tắc · biểu tượng
├── priv_include/screens.hpp              # Screen base + ScreenManager + 9 màn hình
├── priv_include/strings.hpp              # StrId + ui::text() — catalogue Việt/Anh
├── src/box_tracker.cpp
├── src/canvas.cpp
├── src/theme.cpp
├── src/strings.cpp                       # bảng [ngôn ngữ][StrId], nằm trong flash
├── src/widgets.cpp
├── src/screens.cpp                       # Scan · Menu · Enrol · Capture · People · Settings · Wifi · Device · Update
├── src/ui_kiosk.cpp                      # hai ô canvas, hai ô overlay, công bố nguyên tử
└── test_apps/tracker/{main/test_tracker.cpp, main/idf_component.yml, CMakeLists.txt, pytest_tracker.py}   # khung tổng hợp, không cần camera
```

**Overlay là dữ liệu, không phải lời gọi vẽ.** `ui_kiosk` (L6) không được gọi xuống `cam_task`
và `drv_lcd` (L2) không được biết màn hình nào đang hiện, nên cái đi giữa hai bên là một struct
phẳng khai ở `drv_lcd.h`: tới tám **vùng bản đồ phủ** (`drv_lcd_mask_t`: hình chữ nhật, con trỏ vào
bản đồ kèm bước dòng, bảng màu), tới bốn **hộp rỗng**, cờ `opaque` của màn phủ kín và một số
`serial` tăng mỗi lần vẽ. `drv_lcd_blit_frame` cắt chúng theo từng dải 20 dòng ngay trong vòng gom,
nên overlay đi cùng chuyến với preview chứ không phải một lượt ghi panel thứ hai. Bảng màu nằm sẵn
**theo thứ tự byte của panel** — đường preview không đảo byte, vì khung camera đã đúng chiều rồi.

`ui_kiosk` giữ **hai ô overlay** và công bố bằng một phép ghi con trỏ nguyên tử: nó chỉ điền vào
ô đang không được công bố rồi mới đổi con trỏ, `cam_task` đọc con trỏ một lần cho cả khung. Không
khoá nào trên đường vẽ, và cái giá đúng bằng **một khung chậm** ở lần đổi thẻ.

##### h.4) Màn `Settings` — trang chỉnh, và là chỗ duy nhất đi vào Wi-Fi

**Menu gốc chỉ mang việc, không mang thiết bị.** Nó có đúng ba dòng — *Thêm người*, *Danh sách*,
*Cài đặt* — vì ba dòng ấy là ba thứ người vận hành mở ra để **làm một việc**. Wi-Fi không phải
một việc, nó là một thuộc tính của máy, nên nó nằm **trong** Cài đặt như mọi điện thoại đặt nó,
không phải một dòng ngang hàng ở menu gốc. Luật chung: cái gì trả lời *"máy đang thế nào"* thì
vào Cài đặt; cái gì trả lời *"tôi muốn làm gì"* mới được đứng ở menu gốc.

**Trang Cài đặt là những thẻ nhóm, không phải một danh sách trơ.** Nền tối, mỗi nhóm là một **thẻ
bo góc** sáng hơn nền một bậc, các nhóm cách nhau một khoảng. Đó là cách mọi hệ điều hành điện
thoại xếp trang này, và nó có lý do: mắt đọc bốn nhóm ba dòng nhanh hơn đọc một cột mười hai dòng,
vì khoảng trắng giữa hai thẻ đã làm sẵn việc phân loại.

Mỗi dòng có ba phần, trái sang phải: **ô biểu tượng vuông bo góc** mang màu riêng, **nhãn**, và
**giá trị** màu xám. Giá trị xám là thứ trả lời câu hỏi mà không bắt người ta chạm vào: dòng Wi-Fi
hiện luôn tên mạng đang nối, nên phần lớn lần mở Cài đặt kết thúc ngay ở đó.

| Thẻ | Dòng | Kiểu | Nguồn |
|---|---|---|---|
| Máy | `Ngôn ngữ` / `Language` | công tắc hai nấc `VI` · `EN` | `ui/lang` (§6.2.1) → `ui_kiosk_set_language()` |
| | `Thiết bị của tôi` | mở trang | màn `Device` |
| Mạng | `Wi-Fi` | mở trang, giá trị = tên mạng đang nối | `net_wifi` qua `main` |
| Màn hình và âm thanh | `Độ sáng` | thanh trượt | `ui/brightness` (§6.2.1) → `drv_lcd_backlight` |
| | `Âm lượng` | thanh trượt | `ui/volume` (§6.2.1) → `drv_audio_set_volume` |

**Dòng ngôn ngữ đứng đầu thẻ đầu, và thứ nhận ra được là hai nấc `VI` · `EN`, không phải nhãn.**
Người cần đổi ngôn ngữ là người **không đọc được ngôn ngữ đang hiện**, nên quy tắc xếp trang
thông thường — "ít dùng thì để dưới" — đảo dấu ở đúng dòng này: nó phải tìm thấy được mà không
cần đọc gì. Hai mã hai chữ cái làm việc ấy; nhãn thì đi qua catalogue như mọi dòng khác.

Nhãn **không** mang cả hai thứ tiếng, vì ô chứa nó không đủ rộng: một dòng cài đặt chừa 200 px
cho nhãn cộng giá trị, công tắc chiếm 76 px, nên nhãn còn 110 px — đo trên chính bảng advance
đã sinh thì `Ngôn ngữ` là 93 px và `Language` là 92 px, đều lọt, còn `Ngôn ngữ / Language` là
**205 px** và sẽ bị cắt thành `Ngôn ng…`. Đây là ví dụ đúng của luật ngay dưới: chọn từ ngắn
hơn lúc viết catalogue, không nới ô.

**Catalogue là một bảng hằng trong flash, không phải file nạp lúc chạy.** `strings.cpp` khai một
bảng `kRows[]`, mỗi dòng `{ StrId, tiếng Việt, tiếng Anh }`, tức mọi chuỗi nằm ở `.rodata` và đổi
ngôn ngữ chỉ là đổi cột đọc — không cấp phát, không đọc flash qua SPI1, nên `ui_task` gọi được trong
chính vòng vẽ (§5.1 cấm đọc flash ở đó). Giá phải trả đo trên `strings.cpp.obj` là **5.402 B**
flash cho 110 chuỗi hai thứ tiếng cùng mã tra, rẻ hơn nhiều so với một phân vùng asset và một đường
nạp.

**Bảng phải đủ và phải đúng thứ tự, và trình biên dịch nói điều đó chứ không phải người đọc.**
`strings.cpp` chốt hai `static_assert`: số dòng bằng `StrId::Count`, và dòng thứ `i` mang đúng
`StrId` thứ `i`. Thiếu một chuỗi là không biên dịch được; xếp nhầm chỗ một dòng cũng vậy. Đó là
cách §3.1 luật 1 của `CLAUDE.md` được thi hành ở phía firmware, tương ứng với `tsc` ở phía
dashboard.

**Không sinh lại font khi thêm tiếng Anh.** `gen_font.py` đã rasterise trọn ASCII 0x20–0x7E,
mà tiếng Anh không dùng ký tự nào ngoài dải đó, nên bốn bảng glyph giữ nguyên từng byte. Luật
kèm theo: **chuỗi tiếng Anh không được mang ký tự ngoài ASCII cộng `·…°`** — một dấu gạch dài
hay dấu nháy cong sẽ lặng lẽ biến mất khỏi màn hình chứ không báo lỗi.

**Câu tiếng Anh dài hơn thì bị cắt, không làm vỡ hàng.** `Canvas::text()` đã cắt bằng `…` ở
`max_w`, nên rủi ro duy nhất là một nhãn cụt nghĩa — thứ phải xử lý bằng cách chọn từ ngắn hơn
lúc viết catalogue, không phải bằng cách nới ô.

**Thông tin máy là một trang riêng, không phải mấy dòng nhét cuối trang Cài đặt.** Phiên bản
firmware, mã máy, số người trong bảng, số bản ghi chờ gửi, RAM còn — người ta tìm chúng đúng
một lần mỗi vài tháng, lúc có sự cố. Để chúng nằm thường trực dưới hai thanh trượt là bắt mọi
lần chỉnh độ sáng phải cuộn qua một bảng số không ai đang cần. Màn `Device` giữ chúng, và
dòng *Thiết bị của tôi* là đường vào.

**Thanh trượt ghi NVS khi thả tay, không khi kéo.** Kéo một thanh trượt sinh vài chục lần chạm;
ghi NVS mỗi lần là ghi flash theo nhịp ngón tay, đúng thứ §6 cấm. Nên phần cứng nghe **ngay** ở
mỗi lần chạm — đèn nền và âm lượng đổi tức thì để người ta thấy mình đang chỉnh cái gì — còn NVS
chỉ nhận **một** phép ghi lúc ngón tay rời màn.

Một lần kéo **dính vào thanh nó bắt đầu**: ngón tay trôi sang thanh kia vẫn chỉnh thanh cũ, và thả
tay ở đâu cũng là thả. Độ sáng có sàn `UI_MIN_BRIGHTNESS` (10 %), cả lúc kéo lẫn lúc khởi động, vì
0 % là panel tối hẳn mà không còn cách nào nhìn thấy thanh để kéo lên. Panel chỉ vẽ lại khi mức
thật sự đổi, và một lần nhấn chỉ vẽ lại khi thứ dưới ngón tay đổi: mỗi lần vẽ màn phủ kín là ghi lại
cả panel.

Những con số ấy do `main` đưa xuống qua `ui_kiosk_set_facts()` và `ui_kiosk_set_net()`, từ những gì
nó với tới được **mà không đọc flash**: đọc flash qua SPI1 là tắt cache và ngắt trên cả hai lõi
(§5.1). `ui_kiosk` chỉ hiện chữ và trả về con số người dùng vặn; nó không gọi tầng dịch vụ nào và
không chạm NVS (§4.5.4 luật 2) — `main` cầm cả hai đầu ấy.

##### i) Vòng đời đối tượng — dựng một lần, không bao giờ hủy

```cpp
// src/svc_vision.cpp
static AiDetector s_detector; static AiLiveness s_liveness;        // 4 adapter thật, tĩnh
static AiEmbedder s_embedder; static FacedbMatcher s_matcher;
static VisionPipeline s_pipeline(s_detector, s_liveness, s_embedder, s_matcher);

extern "C" esp_err_t svc_vision_init(const svc_vision_thresholds_t* t) {
    /* cấp bộ đệm crop trong PSRAM một lần, configure(t) */
}
extern "C" esp_err_t svc_vision_step(const camera_fb_t* fb, svc_vision_result_t* out) {
    /* fb do ai_task giữ và trả sau step(); ở đây chỉ đọc */
    *out = s_pipeline.step(frame_of(fb));
    return ESP_OK;
}
```

Mọi đối tượng C++ nằm trong bộ nhớ tĩnh, dựng đúng một lần trong `app_main`, không có destructor nào chạy trong vòng đời thiết bị. RAII vẫn hoạt động đầy đủ cho những thứ **có phạm vi ngắn** (frame, khoá, profile) — đó mới là chỗ cần nó.

##### j) Bảng tổng kết: dùng gì ở đâu

| Component | Lớp chính | Kỹ thuật | Lý do chọn |
|---|---|---|---|
| `common` | `LockGuard` | RAII | Nhả mutex trên mọi đường `return` |
| `ai_engine` | `ITfliteModel` → `TfliteModelBase` → 3 lớp con | Kế thừa + template method | Ba model khác nhau ở op resolver và hậu xử lý |
| `svc_vision` | `VisionPipeline`, 4 interface + 4 adapter | Chuỗi thoát sớm; tiêm phụ thuộc qua tham chiếu interface | Kết quả nhanh nhất ba model cho phép; test toàn bộ logic với adapter giả, không cần model |
| `svc_facedb` | `FaceDb`, `IMatcher` | Strategy | Đổi thuật toán so khớp khi quy mô tăng |
| `svc_door` | `IDoor`, `ServoDoor`, `FakeDoor` | Adapter bọc driver C, ra ngoài bằng handle mờ | Chạy máy trạng thái chấm công trên board với cửa giả, không cần servo |
| `svc_attendance` | `kTable` + `attend::next()` | Bảng `constexpr`, **không** virtual | Nhìn hết sơ đồ trạng thái trong 1 màn hình |
| `svc_sync` | `UplinkQueue`, `IPersist`, `ILink` | Composition | Thay LittleFS **và** broker bằng fake khi test: luật "con trỏ đi sau ack" của §6.2.6 chỉ kiểm được khi ép được cả hai bên trả lỗi |
| `ui_kiosk` | `Screen` → 9 lớp con, `ScreenManager`, `BoxTracker` | Kế thừa; bộ bám là giá trị thuần | Chín màn hình cùng vòng đời; khung ngắm đứng yên, bộ bám giữ lại ngoài đường vẽ |

#### 4.5.6 `ai_engine` — mỗi model một thư mục, mỗi runtime một thư mục con

Ba model không gộp chung một cục, và hai runtime không trộn vào nhau. Hậu xử lý, danh sách op và
test của từng model nằm cạnh nhau, sửa nhánh nào chỉ mở một thư mục; phần chỉ đúng cho một
runtime nằm trong thư mục con mang đúng tên runtime ấy:

```
components/ai_engine/
├── include/ai_engine.h                    # mặt tiền C duy nhất cho cả 3 model, cả 2 runtime
├── Kconfig                                # AI_RUNTIME, kích thước 2 arena TFLM, trọng số PSRAM ESP-DL
├── idf_component.yml                      # espressif/esp-dl ==3.3.11 (§4.5.1)
├── src/
│   ├── ai_engine_tflm.cpp                 # mặt tiền TFLM: dựng 2 arena, mở model store, nối 3 model
│   ├── ai_engine_espdl.cpp                # mặt tiền ESP-DL: nối 3 model, cùng ai_engine.h
│   ├── core/                              # dùng chung — KHÔNG chứa gì riêng của model nào
│   │   ├── tensor_view.hpp                # ★ view int8 NHWC + scale + zero point, runtime nào cũng dựng được
│   │   ├── pixels.{hpp,cpp}               # RGB565 → RGB, lấy mẫu bilinear/area, ghi vào tensor int8
│   │   ├── tflm/                          # chỉ TFLM
│   │   │   ├── tflite_model.hpp           # ITfliteModel, TfliteModelBase, view_of(TfLiteTensor*), profiler
│   │   │   ├── model_base.cpp             # TfliteModelBase: arena, interpreter, AllocateTensors
│   │   │   ├── arena.{hpp,cpp}            # cấp phát 16-byte aligned, internal → PSRAM fallback
│   │   │   ├── model_store.{hpp,cpp}      # đọc header partition, trả con trỏ mmap từng entry .tflite
│   │   │   └── profiler.cpp               # MicroProfiler, chỉ bật khi CONFIG_AI_PROFILING
│   │   └── espdl/                         # chỉ ESP-DL
│   │       ├── espdl_model.{hpp,cpp}      # dl::Model trên con trỏ mmap, param_copy, TensorView;
│   │       │                              #   đăng ký op riêng của ai_engine trước model đầu tiên
│   │       ├── espdl_conv_prelu.{hpp,cpp}           # module ConvPRelu: Conv + PReLU trong một nhân (§3.7)
│   │       ├── espdl_conv_slices.{hpp,cpp}          # module ConvSlices: các lát 1×1 ghi thẳng vào tensor ra (§3.7)
│   │       ├── espdl_channel_conv.{hpp,cpp}         # module ChannelConv: tích chập 1-D của ECA dọc trục kênh (§3.7)
│   │       ├── espdl_conv_im2col.{hpp,cpp}          # module ConvIm2col: ô k×k gom thành kênh, chạy nhân 1×1 căn 16;
│   │       │                                        #   ô 3×3 trên 3 kênh đọc thẳng từ ba hàng đệm của ảnh (§3.7)
│   │       ├── espdl_mul_add.{hpp,cpp}              # module MulAdd: cổng ECA nhân rồi cộng residual trong một vòng (§3.7)
│   │       ├── espdl_pointwise_depthwise.{hpp,cpp}  # module PointwiseDepthwise: 1×1 rồi depthwise theo dải hàng (§3.7)
│   │       ├── espdl_spatial_mean.{hpp,cpp}         # module SpatialMean: trung bình H×W mỗi kênh, tổng trong QACC (§3.7)
│   │       ├── clamp_s8_esp32s3.S         # kẹp int8 ở một đỉnh bằng EE.VMIN.S8, cho PointwiseDepthwise (§3.7)
│   │       ├── max_pool_s8_esp32s3.S      # max 2×2 bước 2 bằng EE.VMAX.S8, cho dải ra của PointwiseDepthwise (§3.7)
│   │       ├── mul_add_s8_esp32s3.S       # cổng nhân, đổi lưới residual và cộng trong một vòng PIE, cho MulAdd (§3.7)
│   │       └── conv_row_s8_esp32s3.S      # tích chập cho cả một dãy điểm: 1×1 căn 16 (hàng ô của ConvIm2col,
│   │                                      #   dải của PointwiseDepthwise), 3×3 trên 3 kênh nạp lệch từ ba hàng đệm (§3.7)
│   ├── detection/
│   │   ├── detection.hpp                  # decode_faces, suppress, letterbox_frame — chung hai runtime
│   │   ├── letterbox.cpp                  # khung 480×320 → tensor 160×120, khớp letterbox_params; và phép ngược face_to_frame
│   │   ├── decode.cpp                     # giải mã anchor — khớp 1:1 ml/tasks/detection/postproc
│   │   ├── nms.cpp
│   │   └── tflm/{detect_model.hpp, ops.cpp}   # DetectModel : TfliteModelBase; MicroMutableOpResolver<6>, đếm trên graph thật
│   ├── antispoof/
│   │   ├── antispoof.hpp                  # live_score, crop_face, face_surface — chung hai runtime
│   │   ├── live_score.cpp                 # softmax trên TensorView
│   │   ├── preproc.cpp                    # crop 2,7× + resize về cạnh graph khai (80 hoặc 81); độ nét bề mặt của ô mặt 1,0×
│   │   └── tflm/{spoof_model.hpp, ops.cpp}    # SpoofModel; MicroMutableOpResolver<9>: PRELU của V1SE, LOGISTIC + MEAN của khối SE
│   └── recognition/
│       ├── recognition.hpp                # align_face, normalized_int8 — chung hai runtime
│       ├── align.cpp                      # affine warp 5 landmark → cạnh graph khai (112 hoặc 113)
│       ├── l2norm.cpp
│       └── tflm/{recog_model.hpp, ops.cpp}    # RecogModel; MicroMutableOpResolver<10>: PRELU, khối ECA (MEAN, RESHAPE, LOGISTIC, MUL)
└── test_apps/                             # chuẩn ESP-IDF, host-side chạy bằng pytest-embedded
    ├── detection/{main/test_decode.c, CMakeLists.txt, pytest_decode.py}
    ├── antispoof/{main/test_spoof.c, CMakeLists.txt, pytest_spoof.py}
    ├── recognition/{main/test_align.c, CMakeLists.txt, pytest_align.py}
    └── probe/{main/{test_probe.cpp, CMakeLists.txt}, CMakeLists.txt, sdkconfig.defaults}
                                           # bản dò ESP-DL (§3.7): ảnh dò ở hai ngăn model, khung thật
                                           #   nhúng vào app từ main/probe/ (❌ gitignore, ml/ sinh)
```

**Quy tắc**: `src/core/` không được biết tên bất kỳ model nào. Thứ gì chỉ đúng cho một nhánh thì nằm trong thư mục nhánh đó. Thêm model thứ tư sau này = thêm một thư mục, không sửa `core/`.

**Thư mục con `tflm/` hay `espdl/`, ở cấp nào cũng vậy, chỉ biên dịch khi runtime ấy được chọn;
mọi file khác biên dịch ở cả hai và không được include header nào của TFLM hay ESP-DL.** Vì thế
`find src -path '*/tflm/*'` liệt kê đủ phần riêng của TFLM, và hậu xử lý chung không kéo theo
thư viện runtime nào. ESP-DL chưa có phần riêng theo nhánh (§4.5.5c), nên chỉ `core/` có
`espdl/`; nhánh nào cần thì thêm `<nhánh>/espdl/`.

`src/ai_engine_tflm.cpp` và `src/ai_engine_espdl.cpp` nằm ngoài `core/` chính vì lý do đó: mỗi runtime có **đúng một** chỗ gọi tên cả ba nhánh, để dựng đúng model nào với bộ nhớ nào. `CMakeLists.txt` biên dịch một trong hai theo `AI_RUNTIME`, nên chúng cùng định nghĩa `ai_engine.h` mà không bao giờ cùng có mặt lúc link. `core/` chỉ nhận `tflite::Model*` và một `Arena&`, hoặc một con trỏ `.espdl` và cờ `param_copy`, không biết chúng thuộc nhánh gì.

**Cả hai thư viện runtime vẫn nằm trong `PRIV_REQUIRES`.** IDF gom phụ thuộc của component trước
khi đọc Kconfig (`$IDF_PATH/tools/cmake/build.cmake`), nên một `PRIV_REQUIRES` đặt theo `CONFIG_AI_RUNTIME_*`
không có tác dụng. Thư viện của runtime không chọn vẫn được biên dịch, nhưng không file nào của
`ai_engine` được dựng gọi tới nó.

**Header riêng nằm cạnh file `.cpp` của nó, không ở `priv_include/`** — ngoại lệ có chủ ý của
§4.5.3. Ở component này chính cây thư mục chia runtime và nhánh; một header đặt ở `priv_include/`
sẽ rời khỏi thư mục `tflm/` hay `espdl/` của nó. `PRIV_INCLUDE_DIRS` là `src`, nên mọi `#include`
ghi đường dẫn tính từ `src/` (`"core/tflm/arena.hpp"`, `"detection/detection.hpp"`): đọc dòng
include là biết file thuộc runtime nào.

**Kconfig của `ai_engine`**, không gõ vào code, để `sdkconfig.bench` chỉnh được mà không sửa nguồn:

| Symbol | Mặc định | Nghĩa |
|---|---|---|
| `AI_RUNTIME_TFLM` / `AI_RUNTIME_ESPDL` | **ESP-DL** | `choice AI_RUNTIME`. Chọn runtime được biên dịch và link. TFLM là bản đối chứng, build bằng overlay `test_apps/bench_ai/sdkconfig.tflm` (`make fw-bench-ai RUNTIME=tflm`). Mặc định và `contracts/models.lock.json` luôn cùng runtime (§6.2.2) |
| `AI_ARENA_FAST_KB` | 224 | TFLM. `arena_fast` riêng detect. E8-T7 đo detect dùng 189.628 B |
| `AI_ARENA_BIG_KB` | 1536 | TFLM. `arena_big`, spoof + recog dùng chung. Đo 995.196 B (cặp `0118` + `2106`, E9-T51) |
| `AI_ARENA_FAST_INTERNAL` | n | TFLM. `n` = `arena_fast` ở PSRAM; `y` = xin SRAM nội trước (§3.8) |
| `AI_WEIGHTS_PSRAM_DETECT` | y | ESP-DL. `y` = lúc nạp, chép trọng số detect từ mmap sang PSRAM (`param_copy` của `dl::Model`), sống tới reboot; `n` = đọc thẳng từ mmap. Đo 23/09: chép nhanh hơn ở cả năm model thử (§3 lớp 5, §6.3). Bản chép cho TFLM là E9-T28, chưa có |
| `AI_WEIGHTS_PSRAM_SPOOF` | y | như trên, nhánh spoof |
| `AI_WEIGHTS_PSRAM_RECOG` | y | như trên, nhánh recog |
| `AI_PROFILING` | n | Cả hai runtime: TFLM bật `MicroProfiler`, ESP-DL in `profile_module()` |

Xin `arena_fast` ở SRAM nội mà không đủ chỗ thì `Arena` lùi xuống PSRAM và **log cảnh báo** kèm khối liền lớn nhất còn lại — chạy chậm còn hơn không chạy, nhưng phải thấy được là đã lùi.

Ba trục phân chia này **khớp nhau** ở cả ba nơi — mở cùng một tên thư mục là thấy cùng một nhánh model:

| Nhánh | Python | Firmware | Vector vàng |
|---|---|---|---|
| detection | `ml/src/facepipe/tasks/detection/`<br>`ml/artifacts/detection/` | `ai_engine/src/detection/`<br>`firmware/models/detection/` | `contracts/golden/detection/` |
| antispoof | `…/tasks/antispoof/`<br>`…/artifacts/antispoof/` | `…/src/antispoof/`<br>`…/models/antispoof/` | `…/golden/antispoof/` |
| recognition | `…/tasks/recognition/`<br>`…/artifacts/recognition/` | `…/src/recognition/`<br>`…/models/recognition/` | `…/golden/recognition/` |

#### 4.5.7 Model và asset vào build bằng cách nào

| Loại | Là gì | Vào flash bằng |
|---|---|---|
| `.tflite` (TFLM) · `.espdl` (ESP-DL) | **Artifact của `ml/`**, không phải source. Một ảnh chỉ mang file của **một** runtime, đúng runtime firmware đang biên dịch | `ml/scripts/50_pack_and_flash.sh` → verify sha256 theo `contracts/models.lock.json` (hoặc `--lock` thí nghiệm) → đọc `firmware/models/<nhánh>/meta.json` → gộp `models.bin` → `parttool.py write_partition` xuống `models_0` và `models_1` |
| Font | **Source**: bảng glyph 4bpp sinh từ MiSans bằng `assets/fonts/gen_font.py`, commit ở `firmware/assets/fonts/` | biên dịch thẳng vào `ui_kiosk`, đi cùng ảnh firmware |
| Biểu tượng | vẽ bằng code ở `ui_kiosk/widgets.cpp`, không có file | đi cùng ảnh firmware |
| WAV | **Source**, commit ở `firmware/assets/sounds/` | `assets/build_assets.py` → `assets.bin` → `esptool` ghi partition `assets` |

**Firmware build không nhúng model.** Nhúng thành mảng C thì đổi model phải build lại toàn bộ firmware và mất khả năng OTA riêng model — mà model là thứ đổi nhiều nhất trong dự án này.

#### 4.5.8 Test

| Loại | Nằm ở | Chạy bằng |
|---|---|---|
| Unit từng component | `components/<name>/test_apps/<app>/` | `idf.py -C … build flash` + `pytest_*.py` host-side |
| Parity C ↔ Python | `test_apps/parity/` | đọc `contracts/golden/`, so sánh sai số |
| Đo hiệu năng | `test_apps/bench_ai/`, `bench_mem/` | log đọc bằng `ml/bench/runtime_report.py` (`make fw-bench-ai-run`, `make runtime-report`) |
| Soak | `test_apps/soak/` | chạy 24h, theo dõi rò heap |
| Bản dò ESP-DL | `components/ai_engine/test_apps/probe/` | `make ai-unit`: đồ thị và bản cắt qua `model->test()`, khung thật so từng bit với mô phỏng, giờ từng module qua `profile_module` (§3.7) |

**Không hàm nghiệm thu nào nằm trong `src/` hay header công khai của component.** Quét bus, dò trở kéo, đi bốn màu, rình ngón tay, đo fps, đẩy khung về máy — tất cả ở `test_apps/` của chính component đó. Để trong driver thì nó thành API công khai vĩnh viễn (`ui_kiosk` gọi được `drv_lcd_selftest()`), và mỗi lần boot phải trả giá cho thứ chỉ dùng lúc cắm dây. `Kconfig` của component vì thế không có cờ bật/tắt nghiệm thu: cái gì chỉ chạy lúc bring-up thì không có mặt trong ảnh sản phẩm, không phải bị tắt đi.

Case cần mắt hoặc ngón tay người gắn thêm tag `[manual]`. `app_main` của test app gọi `unity_run_tests_by_tag("[manual]", true)`, nên vòng tự động bỏ qua chúng, còn người ngồi trước board chọn tay trong menu của IDF test runner.

#### 4.5.9 Ba profile build

`sdkconfig` (file thật) **gitignore**. Chỉ commit các `sdkconfig.defaults*`.

```bash
# dev   — vừa code vừa gỡ lỗi
idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32s3;sdkconfig.dev"  build

# bench — đo số cho E8, phải giống prod về tốc độ nhưng còn trace FreeRTOS và console
idf.py -B build_bench -D SDKCONFIG=build_bench/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32s3;sdkconfig.bench" build

# prod  — bản ship và bản lấy số cuối cho báo cáo
idf.py -B build_prod -D SDKCONFIG=build_prod/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32s3;sdkconfig.prod;sdkconfig.secrets" build
```

**Mỗi profile dựng trong thư mục của riêng nó**: `dev` ở `build/` với `firmware/sdkconfig`,
`bench` ở `build_bench/`, `bench_tflm` (bench ghép `sdkconfig.tflm`, §6.2.2) ở `build_bench_tflm/`,
`prod` ở `build_prod/`, bản phát cho đội (§7.7) ở `build_release/` như job release của CI. IDF chỉ lấy `SDKCONFIG_DEFAULTS` cho những khoá **chưa có** trong
`sdkconfig`, nên dựng một profile đè lên `sdkconfig` của profile khác là giữ nguyên khoá của
profile kia: `bench` sau một lần `dev` vẫn chạy `-Og` với gdbstub, `prod` vẫn mang
`CONFIG_APP_CONSOLE=y`. Cũng vì thế `make` bỏ `sdkconfig` của một profile khi một file defaults
của nó mới hơn nó, còn `prod` và bản phát thì lần nào cũng bắt đầu từ đúng các file defaults.

**`sdkconfig.secrets` là file duy nhất mang bí mật vào firmware**, và nó gitignore. Nó giữ đúng
một dòng `CONFIG_NET_PROVISION_BOOTSTRAP_TOKEN="…"`. `dev` và `bench` nối nó vào khi có, nên
board trên bàn cũng tự đăng ký được như máy xuất xưởng. Không có file thì token rỗng,
`net_provision` báo "bản này không mang token lô" và không gọi gì. `prod` thì không có đường
lùi: `make fw-prod` từ chối dựng khi thiếu file, vì một máy xuất xưởng không tự đăng ký được là
một máy phải có người cắm USB. `firmware/sdkconfig` cùng các thư mục `build*` cũng chứa token
sau khi dựng, và đều đã gitignore.

⚠️ **Không dùng `-DCMAKE_BUILD_TYPE=Release`.** ESP-IDF không hỗ trợ cách đó để đổi mức tối ưu; phải đi qua `CONFIG_COMPILER_OPTIMIZATION_*`.

##### Mức tối ưu trình biên dịch

| Kconfig | Cờ | Dùng ở |
|---|---|---|
| `CONFIG_COMPILER_OPTIMIZATION_DEBUG` | `-Og` | `dev` — mặc định của IDF, backtrace và biến còn đọc được |
| `CONFIG_COMPILER_OPTIMIZATION_SIZE` | `-Os` | không dùng — flash 16 MB, app 3 MB, size không phải ràng buộc |
| **`CONFIG_COMPILER_OPTIMIZATION_PERF`** | **`-O2`** | **`bench` và `prod`** |
| `CONFIG_COMPILER_OPTIMIZATION_NONE` | `-O0` | không dùng |

`-O2` tăng nhẹ kích thước binary nhưng gần như chắc chắn tăng tốc phần code C xung quanh inference. ⚠️ Nếu code có undefined behavior thì mức tối ưu cao hơn có thể **làm lộ bug vốn không xuất hiện ở `-Og`** — nên `bench` và `prod` phải chạy qua đủ bộ test, đừng chỉ test ở `dev`.

**Kernel conv của ESP-NN là assembly viết tay**, cờ trình biên dịch không đụng tới. `-O2` ăn ở phần C tự viết: `decode`, `nms`, `align`, `l2norm`, `cosine`, quality gate — cộng lại vẫn là phần đáng kể của mỗi lần nhận diện.

##### Bảng cấu hình theo profile

| Kconfig | `dev` | `bench` | `prod` | Vì sao |
|---|---|---|---|---|
| `COMPILER_OPTIMIZATION_*` | `DEBUG` | `PERF` | `PERF` | |
| `COMPILER_OPTIMIZATION_ASSERTION_LEVEL` | full | silent | **silent** | Bỏ chuỗi assert và tên file nguồn khỏi binary |
| `COMPILER_STACK_CHECK_MODE` | `NORM` | `NONE` | `NONE` | Stack canary tốn chu kỳ ở mọi lần gọi hàm |
| `LOG_DEFAULT_LEVEL` | `INFO` | `INFO` | `WARN` | Ở `DEBUG` driver SPI tự trace ~850 dòng/giây vào console USB-CDC; một lần ghi console bị chặn là chặn task preview, màn đứng hình. Muốn chi tiết một tag thì nâng tag ấy lúc chạy, `LOG_MAXIMUM_LEVEL` còn giữ chuỗi |
| `LOG_MAXIMUM_LEVEL` | `VERBOSE` | `INFO` | `WARN` | Biên dịch bỏ hẳn chuỗi log, không chỉ ẩn lúc chạy |
| `HEAP_POISONING` | `LIGHT` | `NONE` | `NONE` | Poisoning làm mọi `malloc` chậm đi |
| `FREERTOS_USE_TRACE_FACILITY` | y | **y** | n | `bench` cần để đo tải từng core |
| `FREERTOS_GENERATE_RUN_TIME_STATS` | n | **y** | n | |
| `AI_PROFILING` (Kconfig riêng) | n | n | n | In giờ từng op **sau mỗi lần invoke**, nên bật trên kiosk là làm sai chính số `bench` đo; giờ từng module đo bằng app dò (`make ai-profile`, §4.5.8), cờ chỉ bật tay khi soi một op |
| `ESP_SYSTEM_PANIC` | `GDBSTUB` | `PRINT_REBOOT` | `PRINT_REBOOT` | |
| `SECURE_BOOT` / `SECURE_FLASH_ENC` | n | n | n | Bật ở E13-T3 cùng NVS encryption: đốt eFuse là **một chiều** trên board được nạp, chủ repo quyết lúc nào |
| `NET_MQTT_REQUIRE_TLS` | n | n | **y** | Bàn thử còn nối broker không TLS; bản ship thì không bao giờ (§6.2.1) |
| `APP_CONSOLE` | y | y | **n** | Console ghi được mọi khoá NVS qua USB (§6.2.1) |

> `bench` cố tình **giống `prod` về tốc độ** (`-O2`, không assert, không poisoning) và chỉ khác ở chỗ còn trace FreeRTOS để đo tải từng core, cùng console. Đo trên `dev` rồi báo cáo là số sai — `-Og` chậm hơn đáng kể.

##### Cấu hình chung cho cả ba profile (`sdkconfig.defaults.esp32s3`)

| Kconfig | Giá trị | Vì sao |
|---|---|---|
| `ESP_DEFAULT_CPU_FREQ_MHZ` | 240 | |
| `ESP32S3_INSTRUCTION_CACHE_32KB` + `ICACHE_ASSOCIATED_WAYS_8` | y | Vòng lặp inference phải nằm gọn trong I-cache |
| `ESP32S3_DATA_CACHE_64KB` + `DATA_CACHE_LINE_64B` | y | Trọng số model đọc qua D-cache từ flash mmap |
| `SPIRAM_MODE_OCT` + `SPIRAM_SPEED_80M` | y | `arena_big` nằm ở PSRAM |
| **`ESPTOOLPY_FLASHMODE_QIO` + `ESPTOOLPY_FLASHFREQ_80M`** | y | ★ Trọng số `.tflite` đọc **trực tiếp từ flash qua mmap** (§6.2.2), và ESP-DL chép `.espdl` từ đúng mmap ấy lúc nạp. DIO 40 MHz làm chậm inference TFLM thấy rõ — đây là chỗ hay bị bỏ sót nhất |
| `FREERTOS_HZ` | 1000 | Tick 1 ms cho preview mượt |
| `FREERTOS_UNICORE` | **n** | Cần 2 core theo §5.1 |
| `BT_ENABLED` | **n** | Tiết kiệm ~60 KB SRAM nội, dự án không dùng Bluetooth |
| `SPIRAM_FETCH_INSTRUCTIONS` | **n** | ⚠️ Bật là đẩy code sang PSRAM → **chậm đi**. Chỉ dùng khi hết flash, không phải trường hợp này |
| `SPIRAM_RODATA` | **n** | Lý do như trên |

##### Đặt mức tối ưu riêng cho một component

Giữ `-Og` toàn cục lúc dev nhưng vẫn muốn `ai_engine` chạy nhanh để đo thử:

```cmake
# components/ai_engine/CMakeLists.txt
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)
```

Dùng khi cần đo nhanh giữa lúc đang gỡ lỗi. **Không dùng để chốt số cho báo cáo** — số chính thức lấy từ profile `bench`.

#### 4.5.10 Khởi động — ngoại vi nào hỏng thì dừng boot

**Không phải ngoại vi nào hỏng cũng được chặn boot.** `app_main.c` khởi tạo tuần tự, nhưng
`ESP_ERROR_CHECK` cho **mọi** lời gọi nghĩa là một con hỏng thì cả máy chấm công không lên.
Chia hai nhóm:

| Nhóm | Thiết bị | Hỏng thì |
|---|---|---|
| **Sống còn** | `sys_storage`, `bsp_board`, `drv_lcd`, `ui_kiosk`, `drv_ioexp`, `drv_camera`, `drv_servo`, `svc_attendance` | dừng boot — không có chúng thì không chấm công được, cũng không báo được cho người dùng biết vì sao |
| **Suy giảm được** | `ai_engine`, `svc_facedb`, RTC của `sys_time`, `drv_touch`, `drv_tof`, `drv_audio`, `net_wifi` | log rồi đi tiếp. Gói model không nạp được thì máy chạy mù và nói ra trên kính (§4.5.5h); riêng gói model đang chạy thử thì lùi ngăn rồi khởi động lại (A/B dưới đây). File bảng mặt không đọc được thì máy mở bảng rỗng và xin lại cả danh sách (§6.2.4); chỉ khi `svc_facedb` không dựng nổi bảng trong PSRAM thì máy mới chạy mù. RTC vắng thì giờ đợi SNTP. Cảm ứng chỉ phục vụ màn cài đặt và ghi danh, ToF chỉ đánh thức máy, loa chỉ báo mở cửa, Wi-Fi chỉ đưa bản ghi đi: mất chúng là mất tính năng, không mất máy |

Đây là đúng cách `ai_engine` đã làm với ảnh model thiếu nhánh ở §6.2.2, áp cho ngoại vi.
Thiết bị suy giảm được thì tầng trên phải hỏi trạng thái trước khi dùng, thay vì cho rằng
`app_main` đã bảo đảm nó có.

---

### 4.6 `backend/` — NestJS + TypeScript

```
backend/
├── Dockerfile                        # multi-stage: build → node:24-alpine
├── .env.example                      # ✅ commit — mọi biến, giá trị giả
├── .env                              # ❌ gitignore — giá trị thật, không bao giờ commit
├── package.json  ├── tsconfig.json  ├── tsconfig.build.json  ├── nest-cli.json
├── prisma.config.ts                  # ★ url của datasource + lệnh seed (Prisma 7)
├── prisma/{schema.prisma, migrations/, seed.ts, demo.ts}
├── test/*.e2e-spec.ts                # e2e, chạy bằng runner sẵn có của Node, song song
├── test/*.e2e-alone-spec.ts          # ★ e2e ghi lên cả bảng, chạy sau cùng, từng file một
├── test/notice-*.e2e-spec.ts         # ★ §9.21.4 — phép thử bắt buộc của tin và việc, mỗi nhóm một file:
│                                     #   items, audience, sweeps, attendance, channels, feed, kinds,
│                                     #   list; push chạy riêng là notice-push.e2e-alone-spec.ts, lượt
│                                     #   đối soát trên dữ liệu mọi bộ khác để lại là
│                                     #   notice-reconcile.e2e-alone-spec.ts
├── test/teardown.ts                  # ★ dọn thứ không cascade theo dữ liệu suite tạo ra
├── test/fixtures.ts                  # ★ dựng thứ suite cần mà seed tối thiểu không có: loại phép, publish thay kiosk;
│                                     #   một cách đăng nhập (postLogin, signIn), tách ô CSV, pháp nhân của seed
└── src/
    ├── main.ts                       # chỉ mở cổng; mọi cấu hình nằm ở bootstrap.ts
    ├── bootstrap.ts                  # ★ helmet, CORS, cookie, ValidationPipe, Swagger
    ├── app.module.ts
    ├── config/
    │   ├── env.schema.ts             # ★ zod — NƠI DUY NHẤT đọc process.env (§4.4)
    │   └── configuration.ts          # ConfigModule.forRoot, validate lúc boot
    ├── common/
    │   ├── generated/                # ★ sinh từ contracts/schema — commit, KHÔNG sửa tay
    │   ├── guards/{jwt-auth.guard.ts, jwt-refresh.guard.ts, roles.guard.ts, device-auth.guard.ts}
    │   ├── cache/{cache.module.ts, cache.service.ts, cache-keys.ts}
    │   ├── decorators/  ├── filters/  ├── dto/
    │   ├── interceptors/{audit.interceptor.ts, change.interceptor.ts}   # ★ §9.24 · §9.4 — mỗi lần ghi: một dòng sổ, một tin feed
    │   ├── scope/{scope.module.ts, scope.service.ts, viewer.ts,
    │   │          department-subtree.ts}   # ★ §9.4 — ai thấy ai; một phòng ban kéo theo cả nhánh dưới nó
    │   │   reach.ts                  # ★ §9.4 — route bàn giấy khai loại phạm vi; danh mục chung chỉ đọc khi bị giới hạn
    │   ├── storage/{storage.module.ts, object-store.ts}   # ★ §4.8 — một cửa vào MinIO: bucket `releases` và `voices`
    │   └── csv.ts                    # ★ một bộ ghi CSV cho mọi nơi xuất file
    ├── modules/
    │   ├── auth/     └── strategies/{jwt.strategy.ts, jwt-refresh.strategy.ts, device.strategy.ts}
    │   │                             #   throttler.storage.ts: bộ đếm hạn mức nằm ở Redis (§7.2)
    │   │                             #   mfa.service.ts · totp.ts: bước mã sáu số, mã dự phòng,
    │   │                             #   khoá sai mã — xác minh hai bước (§9.4)
    │   │                             #   password-policy.ts · common-passwords.generated.ts: mật
    │   │                             #   khẩu mới phải mới, không phổ biến, không chứa chính người ấy (§9.4)
    │   ├── users/    ├── devices/    ├── enrollment/
    │   ├── voices/                   # ★ §7.8 — clip tên: hàng việc suy từ dữ liệu, worker xin và nộp, kiosk tải
    │   ├── employees/                # import.ts đọc dòng và lập việc của từng dòng · workbook.ts đọc và ghi .xlsx (§9.20)
    │   │                             #   bulk.service.ts: thao tác trên một nhóm người đã chọn
    │   ├── attendance/ ├── shifts/   ├── reports/   ├── models/
    │   ├── mqtt/     ├── realtime/
    │   ├── health/                   # ★ §4.8 — cổng kiểm của CD, không cần đăng nhập
    │   ├── audit/audit-actions.ts    # ★ §9.24 — tên hành động, khai một chỗ
    │   │                             # ── §9 quản trị nhân sự ──
    │   ├── org/                      # Department (cây), JobTitle, hợp đồng
    │   ├── leave/                    # loại phép, số dư, đơn, luồng duyệt; leave-year.service.ts
    │   │                             #   mở số dư năm mới và chuyển phép (§9.5)
    │   ├── payroll/                  # kỳ lương, lượt chạy, phiếu, dòng phiếu
    │   ├── compensation/             # lương theo thời hạn, người phụ thuộc
    │   ├── policy/                   # PayrollPolicy + TaxBracket theo ngày hiệu lực
    │   ├── timesheet/                # AttendanceDay: từ lượt quẹt thành ngày công
    │   ├── search/                   # ★ §9.20 — một ô ra người, phòng ban, đơn, phiếu
    │   ├── notifications/            # ★ §9.21.4 — tin của từng người, việc của cả nhóm, ai đã xử lý
    │   │   ├── notifications.controller.ts · notifications.service.ts · mailer.service.ts · dto/
    │   │   ├── notice-kinds.ts       # ★ bảng tra mỗi loại: nhóm, mức, người nhận, mốc nhắc, khi nào
    │   │   │                         #   đóng, mặc định từng kênh — Record phủ kín NoticeKind
    │   │   ├── audience.service.ts   # ★ audienceOf: ai nhận một việc, cùng vị từ với hộp chờ duyệt
    │   │   ├── notice-items.service.ts   # ★ mở, đóng một lần, nổi lại ở mốc, nhận, đóng tay
    │   │   ├── subjects.service.ts   # ★ dựng người và ngày của chủ thể lúc đọc, qua phạm vi người xem
    │   │   └── sweeps/{contracts, probation, tasks, documents, stalled, kiosk, backup, attendance,
    │   │                release, recapture, reconcile, cleanup}.sweep.ts
    │   │                             # ★ mỗi lượt quét một file; stalled nhắc mọi hàng đợi của hộp,
    │   │                             #   khiếu nại theo hạn trả lời; reconcile đóng việc mà bảng
    │   │                             #   nghiệp vụ đã xong, cleanup dọn tin quá NOTICE_KEEP_DAYS
    │   ├── assets/                   # ★ §9.16 mục 11 — cấp và thu là dòng, không phải ô
    │   ├── certificates/             # ★ §9.17 mục 5 — giấy xác nhận, số hiệu do CSDL cấp
    │   ├── profile/                  # ★ §9.17 mục 6 — đổi thông tin cá nhân qua duyệt
    │   ├── disputes/                 # ★ §9.17 mục 11 — khiếu nại phiếu lương, có hạn trả lời
    │   ├── onboarding/               # ★ §9.16 mục 10 — mẫu theo chức danh, sinh ra bản thể hiện
    │   └── documents/                # ★ §9.16 mục 9 — bản có phiên bản, và hồ sơ còn thiếu
    ├── queue/
    │   ├── queue.module.ts           # BullMQ, dùng chung kết nối Redis với cache
    │   ├── queues.ts                 # ★ tên hàng đợi + kiểu job, khai một chỗ
    │   └── processors/{report, notify, timesheet, payroll, people, leave}.processor.ts
    └── database/{database.module.ts, prisma.service.ts, redis.service.ts}
```

**Khối này là ESM, không phải CommonJS.** NestJS 12 phát hành `"type": "module"` và không còn
bản CommonJS nào, nên `backend/package.json` cũng phải khai `"type": "module"`. Hệ quả chạm vào
mọi file: import tương đối phải mang đuôi `.js` kể cả khi nguồn là `.ts`, và bộ sinh của
`contracts/` phát đúng dạng ấy. TypeScript ghim ở 6.x vì `@nestjs/cli` 12 tự kéo `typescript ~6.0`.

**Cấu hình ứng dụng nằm ở `bootstrap.ts`, không ở `main.ts`.** `main.ts` chạy ngay khi được
nhập, nên một bộ test muốn dựng ứng dụng thật buộc phải dựng lại cấu hình bằng tay — và bản
dựng lại ấy **âm thầm khác bản thật**: thiếu Swagger, thiếu helmet, thiếu đúng một tuỳ chọn nào
đó, rồi test xanh cho một ứng dụng không ai chạy. Một hàm nhận `INestApplication` và gắn đủ mọi
thứ lên nó thì `main.ts` gọi được mà bộ test cũng gọi được, và cái chạy trong test **là cái
chạy trên máy chủ**.

**E2E chạy bằng `node --test`, không phải Jest.** Jest nạp module ESM qua registry riêng của
nó, và `@nestjs/throttler` là CommonJS `require()` vào `@nestjs/common` vốn là ESM — Jest gọi đó
là vòng `require(esm)` và từ chối, trong khi Node chạy được từ v22. Runner của Node không có
tầng ấy. Đổi lại nó **không tự biên dịch TypeScript**: `tsx` dùng esbuild mà esbuild không phát
`emitDecoratorMetadata`, thứ DI của Nest dựa vào để đọc kiểu tham số constructor, nên bộ test
được `tsc` biên dịch ra `dist-test/` rồi mới chạy. Chậm hơn một nhịp biên dịch, đổi lấy việc
**thứ đem ra chạy là thứ trình biên dịch thật sự phát ra**, không phải một bản dịch thứ hai.

**Prisma 7 tách url ra khỏi `schema.prisma`.** Khối `datasource` chỉ còn khai `provider`; chuỗi
kết nối nằm ở `prisma.config.ts`, và `PrismaClient` nhận một driver adapter (`@prisma/adapter-pg`)
thay vì tự mở kết nối. `prisma.config.ts` với `prisma/seed.ts` là **hai tiến trình CLI riêng**,
không bao giờ khởi động Nest, nên chúng tự nạp `.env` — ngoại lệ duy nhất của luật một cửa ở
§4.9. `seed.ts` vẫn gọi `validateEnv()`; `prisma.config.ts` chỉ cần đúng một biến và lấy nó
bằng helper `env()` của chính Prisma, vì file ấy được CLI nạp trước khi mã của khối chạy.

**`seed.ts` và `demo.ts` là hai việc khác nhau, nên là hai file.** `seed.ts` là bộ mồi tối
thiểu mà bộ test dựa vào: sáu tài khoản, một chính sách lương, một ca. Nó phải chạy trong vài
giây và ra đúng một kết quả, vì mỗi suite e2e đều gieo trên nó. `demo.ts` dựng một công ty giả
cỡ vài nghìn người để nhìn giao diện dưới dữ liệu thật — cây phòng ban, thang chức danh, hợp
đồng, lịch sử chấm công và tiền lương nhiều tháng. Gộp hai thứ này là biến `prisma db seed`
thành lượt sinh hàng triệu dòng, và bộ test trả giá cho một việc nó không cần.

**Suite chạy song song trên một cơ sở dữ liệu, nên thao tác toàn bảng không chia được thì chạy
riêng.** Runner của Node mở mỗi file một tiến trình, và mỗi suite giữ hàng riêng bằng mã nhân
viên riêng — đủ cho mọi thao tác nhắm vào hàng của chính nó. Thao tác nhắm vào **mọi hàng thoả
điều kiện** thì phải chia theo thứ suite tự giữ: dựng ngày công theo một ngày, chạy lương theo
một kỳ, quét đơn trễ theo tuổi đơn, và mỗi suite chọn ngày, kỳ, tuổi của riêng nó. Mở đăng nhập
hàng loạt (§9.4) không có gì để chia: nó mở cho mọi hồ sơ đang chờ, kể cả người mới mà suite
nhận việc vừa dựng và đang đợi tự mở login cho. Đo được: một lượt đỏ trên bốn, `LOGIN_EXISTS`.
Nên suite ấy mang đuôi `.e2e-alone-spec.ts` và chạy sau khi các suite kia đã xong. Né bằng cách
đổi dữ liệu của suite bị giẫm thì chỉ che một triệu chứng: suite kế tiếp dựng một hồ sơ đang
chờ sẽ bị giẫm y hệt.

Hai ràng buộc của `demo.ts`, cả hai đều là lý do nó tồn tại thay vì một file SQL:

1. **Nó gọi `calculate()` của `payroll/`, không tự tính lương.** Một phiếu lương gieo bằng số
   bịa là một phiếu lương nói dối về chính bộ máy đang được đem đi bảo vệ. Cùng lý do ấy,
   ngày công phải sinh trước rồi phiếu lương đọc ngược lên nó, đúng chiều mà `PayrollService`
   đọc — giờ làm thêm chỉ được trả khi có đơn `OVERTIME` đã duyệt phủ lên ngày đó.
2. **Nó tất định.** Một bộ sinh ngẫu nhiên không hạt giống thì hai lần chạy ra hai công ty, và
   không ảnh chụp màn hình nào trong báo cáo đối chiếu được với dữ liệu đang nằm trong máy.

**`search/` là module riêng vì nó cắt ngang, không thuộc về ai.** Nó đọc `Employee`,
`Department`, `Request` và `Payslip`; nhét nó vào `employees/` là bắt module nhân viên biết về
bảng lương, còn chia thành bốn endpoint tìm kiếm là bắt giao diện gọi bốn lần rồi tự ghép. Một
module chỉ đọc, **không sở hữu bảng nào**, và mọi truy vấn của nó đi qua `ScopeService` đúng như
các module khác — tìm kiếm là đường rò rỉ dữ liệu dễ quên nhất, vì nó trả về mẩu thông tin chứ
không trả về bản ghi đầy đủ.

**Redis giữ ba vai, một kết nối** — `database/redis.service.ts` sở hữu client; `cache/`, `queue/`
và lớp chặn của `auth/` cùng dùng. Ba vai này không được lẫn: hàng đợi mất job là mất việc, cache
mất key chỉ là chậm đi một nhịp, lớp chặn mất bộ đếm thì chỉ yếu đi.

| Vai | Ai dùng | Mất Redis thì sao |
|---|---|---|
| **Cache** đọc nhiều ghi ít | `common/cache/` | API vẫn chạy, rơi thẳng xuống Postgres |
| **Hàng đợi** BullMQ | `queue/` | Job dừng, API vẫn nhận request; request nào đẩy job thì chờ tới khi Redis về, vì đẩy hỏng là mất việc |
| **Lớp chặn**: bộ đếm hạn mức, khoá đăng nhập, mốc cắt phiên | `auth/` | API vẫn chạy: hạn mức và khoá tạm mở, vé đã bị cắt sống tới hạn 15 phút của nó; Traefik vẫn chặn lũ theo IP (§7.2) |

Cache và lớp chặn **không chờ Redis**: `RedisService.quick` bỏ qua lệnh khi client chưa sẵn sàng
và thôi chờ sau 250 ms, coi như không có gì. Client dùng chung đặt `maxRetriesPerRequest: null`
vì BullMQ đòi thế, nên lệnh gửi lúc Redis vắng nằm chờ tới khi Redis về — đo: một `GET` vẫn chờ
sau 3 s. Lớp chặn hỏi Redis trên **mọi** request, nên chờ nó là treo cả API.

**Bảng cache — mỗi khoá một TTL, khai ở `cache-keys.ts`**

| Khoá | Nội dung | TTL | Xoá khi |
|---|---|---|---|
| `report:{type}:{scope}:{range}` | báo cáo đã tổng hợp, theo phạm vi người xem (§9.4) | 15 phút | có bản ghi chấm công mới trong khoảng |
| `scope:under:{employeeId}` | một người và mọi cấp dưới của họ, dù sâu bao nhiêu | 5 phút | đổi quản lý hay phòng ban của bất kỳ ai: xoá cả nhóm |

Cache **chỉ chứa dữ liệu đọc lại được từ Postgres**. Không cache embedding, không cache JWT,
không cache thứ gì mà mất đi là sai nghiệp vụ.

**Bảng hàng đợi BullMQ — khai ở `queues.ts`**

| Queue | Job | Ai đẩy vào | Vì sao không làm đồng bộ |
|---|---|---|---|
| `report` | tổng hợp báo cáo tháng ra file | `reports/` khi người dùng bấm | Quét vài chục nghìn bản ghi |
| `notify` | gửi mail/webhook khi có sự kiện lạ; `notice-fanout`: rải tin và đẩy theo lô 1.000 người, idempotent theo `dedupKey`; mỗi lượt quét của §9.21.4 là một job lặp mang tên riêng theo lịch của nó (`contracts-ending`, `kiosk-alerts`, `documents-due`…); `notice-reconcile` mỗi giờ; `notice-cleanup` mỗi đêm; `notice-rescope`: xếp lại người nhận việc khi danh sách pháp nhân của một bàn giấy đổi (§9.4) | `notifications/` và các lượt quét của nó, `realtime/`, `auth/`, `users/`, `profile/`, `documents/` | Bên thứ ba có thể chậm hoặc chết, và chốt một kỳ ba mươi nghìn phiếu không được đợi ba mươi nghìn lần gọi nhà cung cấp đẩy (§9.9 luật 5) |
| `people` | `leavings-due`: đóng hồ sơ đã qua ngày cuối; `leavings-now`: đóng các hồ sơ một lô cho nghỉ đã tới ngày cuối (§9.14); `faces-unused`: xoá bộ mặt của model không còn kiosk đã duyệt nào chạy (§7.5) | lịch lặp 00:05 của `employees/`; lô cho nghỉ của `employees/`; lịch lặp 02:50 của `enrollment/` | Không ai bấm lúc nửa đêm; lần lỡ được lần sau đóng bù. Một lô tới năm nghìn hồ sơ, mỗi cái cắt phiên và xoá mặt trên mọi kiosk, không vừa trong một request |
| `timesheet` | `build` (một khoảng, theo yêu cầu) · `nightly` (00:30 `APP_TIMEZONE`, ngày hôm qua) · `rebuild` (một ngày của một người sau lượt quẹt trễ, gộp theo người–ngày) | `timesheet/`, `attendance/` | Dựng cả công ty một ngày là quét vài chục nghìn lượt quẹt (§9.8) |
| `payroll` | `run`: tính một lượt lương của kỳ; `deliver`: gửi một phiếu lương, `jobId` theo phiếu nên gửi lại không ra hai thư | `payroll/` khi chạy kỳ và khi gửi phiếu | Một kỳ ba mươi nghìn phiếu, tính và gửi đều không vừa trong một request (§9.9) |
| `leave` | `leave-year`: mở số dư phép năm mới cho mọi người, chuyển phần được mang sang | lịch lặp 00:05 ngày 1/1 theo `APP_TIMEZONE` của `leave/` | Không ai bấm lúc giao thừa; mở lại năm đã mở thì không ghi gì |

Mọi job đặt `attempts` + `backoff` số mũ và `removeOnComplete`, và job nào cũng phải
**idempotent**: BullMQ giao ít nhất một lần, chạy lại phải ra cùng kết quả. Ảnh chấm công chưa có
hàng đợi vì kiosk chưa gửi ảnh; OTA không cần hàng đợi vì nó đi bằng lời mời theo từng máy (§7.7).

**Bảng dữ liệu chính (Prisma)**

| Bảng | Cột đáng chú ý |
|---|---|
| `User` | id, email, passwordHash, role(`ADMIN`/`HR`/`PAYROLL`/`MANAGER`/`EMPLOYEE`/`VIEWER`, §9.4), employeeId, active |
| `Session` | id, userId, tokenHash(unique, băm `jti`), userAgent, ip, lastSeenAt, expiresAt, revokedAt, mfaAt (lúc phiên qua bước mã, §9.4) — một dòng mỗi thiết bị (§9.23 luật 5) |
| `UserMfa` | userId (khoá chính), secret và pendingSecret (`Bytes`, AES-256-GCM dưới `MFA_KEY`), pendingAt, enabledAt, lastStep (bước 30 s của mã đúng gần nhất), backupCodes (HMAC của mã dự phòng chưa dùng), misses, lockedUntil — §9.4. Tách khỏi `User` để không lượt đọc tài khoản nào kéo theo khoá bí mật |
| `Employee` | id, code, fullName, department, active, embeddingVersion (model của bộ mẫu chụp gần nhất, §7.5) |
| `FaceTemplate` | id, employeeId, embeddingVersion (model đã sinh ra mẫu: một bộ mỗi model, khoá `(employeeId, embeddingVersion, templateIdx)`, §7.5), templateIdx, embedding(`Bytes` int8[512], mã hoá lúc lưu), scale(Float), quality, capturedAt |
| `Device` | id, serial, name, location, status(`PENDING`/`APPROVED`/`REVOKED`), tokenHash, prevTokenHash (vé trước, sống tới khi vé mới được dùng, §7.3 bước 5), tokenIssuedAt, tokenExpiresAt (vé đang giữ cấp lúc nào, hết hạn lúc nào, §7.3 bước 5), claimHash, claimFailures (mã nhận máy, §7.3), revokedAt, readmittedAt (khoảng máy nằm ngoài đội, §7.3 bước 6), fwVersion, modelVersion, rosterVersion, lastSeenAt, online, bootedAt (lúc khởi động gần nhất, từ heartbeat), rssiDbm, heapFreeBytes, heapMinFreeBytes, psramFreeBytes, pendingUplinkCount, activeSlot, bootCount, healthAt (số đo của nhịp sống gần nhất và lúc nhận nó, §4.8), otaReleaseId, otaOfferedAt (lời mời cập nhật gần nhất, §7.7), otaNextReleaseId, otaPressedAt, otaPressedById (lần bấm Cập nhật đang chạy: bước kế, lúc bấm, người bấm, §7.7), embeddingVersion (§7.5), clockSkewMs (§9.8). Cột otaNextActorId còn lại chờ lượt co (§9.22.3c), không ai đọc |
| `DeviceEnrollment` | deviceId, employeeId, state(`ASSIGNED`/`ENROLLED`/`RETAKE`/`REVOKED`), templateIdx, sessionAt, sessionOpenedAt (phiên chụp cửa này mở, §7.5), revokedAt (lúc cặp sang `REVOKED`, §9.8), updatedAt |
| `DeviceCommand` | cmdId(uuid), deviceId, action, payload(json), issuedBy, expiresAt, state, resultNote |
| `DeviceEvent` | id, deviceId, seq(unique per device, rỗng được), type, severity, employeeId, livenessScore, cmdId, message, ts |
| `AttendanceRecord` | id, localId(unique per device), employeeId, deviceId, ts, receivedAt (giờ server nhận), direction(`IN`/`OUT`), score, livenessScore, doorOpened, capturedOffline, clockUnsynced, questionableTime (§9.8), hold(`LATE`/`CLOSED_PERIOD`) · review(`PENDING`/`ACCEPTED`/`REJECTED`) · reviewedById · reviewedAt · reviewNote (lượt chờ HR duyệt, §9.8), photoUrl |
| `Shift` / `ShiftAssignment` | startTime, endTime, graceMinutes |
| `Release` | releaseId(uuid), target(`FIRMWARE`/`MODELS`/`ASSETS`), version, path (khoá object trong bucket `releases` của MinIO; rỗng khi đã dọn), sha256, sizeBytes, minFwVersion (MODELS, bắt buộc), requiresModels (FIRMWARE, tuỳ chọn, §7.7), runId, embeddingVersion (§7.5), notesVi, notesEn (ghi chú cho người dùng theo ngôn ngữ, §7.7), rolloutState. Hai cột summary, notes còn lại chờ lượt co (§9.22.3c), không ai đọc. |
| `AuditLog` | actorId, action(từ `audit-actions.ts`), subjectType, subjectId, meta(json), ts — §9.24 |

Mười ba bảng. `AttendanceRecord.localId` là khoá chống trùng cho cơ chế at-least-once của
kiosk — unique index `(deviceId, localId)`.

**`Device.status` tồn tại vì §7.3 trả hai mã khác nhau cho cùng một lời gọi.**
`POST /devices/register` trả 202 khi máy còn `PENDING` và 200 khi đã duyệt, nên trạng thái ấy
phải là một cột chứ không suy ra từ chỗ `tokenHash` có rỗng hay không: một máy bị thu hồi cũng
có `tokenHash` rỗng mà ý nghĩa ngược hẳn.

**`Device.rosterVersion` là nửa server của con trỏ hội tụ.** Máy khai số của nó trong mọi
`heartbeat`; server so với số mình giữ rồi đẩy đúng phần còn thiếu (§7.5). Không lưu thì mỗi
lần một máy nối lại đều phải đẩy toàn bộ danh sách.

**`DeviceEnrollment` là một dòng cho mỗi cặp `(employeeId, deviceId)`, không phải một cờ trên
`Employee`.** Một fleet năm kiosk thì "đã thêm" không trả lời được câu "thêm ở đâu", và `ASSIGN`
của §7.5 cần chỗ đứng trước khi có template: máy hiện danh sách chờ từ chính các dòng `ASSIGNED`.

**`DeviceCommand` giữ lệnh đã gửi để kết quả có chỗ nối vào.** `down/cmd` mang `cmdId`, kết quả
quay về `up/event` kèm đúng `cmdId`. Không lưu lệnh thì kết quả là một dòng mồ côi, và câu hỏi
"ai bấm mở cửa lúc chín giờ, lệnh có chạy không" không có nơi nào trả lời.

Chỉ `ADMIN` gửi lệnh, qua `POST /devices/:id/commands` với đúng các trường của
`device_cmd.schema.json` trừ ba trường server tự điền: `cmdId`, `ts` và `expiresAt` = lúc gửi cộng
`DEVICE_COMMAND_TTL_SECONDS`. Server ghi dòng `QUEUED` trước, publish QoS 1 không retained theo ba luật
của `down/cmd` (§4.8), broker nhận thì dòng thành `SENT`. Máy chưa duyệt hay đã thu hồi bị từ chối bằng
`DEVICE_NOT_APPROVED`; máy offline bằng `DEVICE_OFFLINE`, vì phiên sạch của kiosk không giữ tin chờ nó.
`COMMAND_DONE` hay `COMMAND_REJECTED` trên `up/event` nối về dòng qua `cmdId`, đổi `state` và ghi
`resultNote` bằng `message` của kiosk; dòng đã đóng không đổi nữa, nên một kết quả giao lại không viết
đè. Dòng `SENT` quá `expiresAt` mà chưa có kết quả đọc là `EXPIRED` lúc đọc, không cần lượt quét. Mỗi
lệnh một dòng audit mang người bấm.

**Trang một máy có khối *Lệnh*, và kết quả của mỗi nút hiện ra ở nơi người bấm nhìn.** Các nút: mở
cửa, đồng bộ giờ, chẩn đoán, đổi vé, *Đổi cấu hình* mở một form `SET_CONFIG` mà ô để trống là giữ
nguyên, *Đổi ngăn model* và khởi động lại. Hai nút cuối làm máy khởi động lại nên hỏi xác nhận; hộp của
*Đổi ngăn model* nêu ngăn đang chạy, đọc từ `activeSlot` của nhịp sống gần nhất, nêu ngăn sẽ thử, và
nói rằng ngăn ấy không nạp được thì máy tự về ngăn cũ (§4.8). Máy chưa từng báo ngăn thì nút khoá, vì
đoán ngăn là gửi một lệnh chắc chắn bị từ chối. Dưới các nút là những lệnh gần đây với trạng thái,
tự cập nhật qua feed `event`. Dòng hết hạn nói luôn vì sao: máy không trả lời trước hạn — thường vì nó
vừa khởi động lại hay rớt mạng mà server chưa kịp thấy — và lệnh không được giữ lại chờ máy, nên bấm
lại khi máy đã nối. `resultNote` là câu tiếng Anh của firmware, nên trang dịch những câu
nó biết sang ngôn ngữ người xem và để nguyên câu lạ: hiện chữ gốc vẫn hơn đoán nghĩa. Hai lệnh có
kết quả nằm ngoài câu ghi chú. *Chẩn đoán* làm máy phát ngay một nhịp sống, nên câu trả lời là thẻ
*Sức khoẻ máy* đổi giờ đo (§4.8). *Đổi vé* chỉ xếp lượt; vé mới về sau vài giây qua
`POST /devices/me/token` (§7.3 bước 5), nên câu trả lời là dòng *Vé truy cập* của cùng thẻ đổi giờ
cấp.

**`DeviceEvent` tách khỏi `AuditLog` vì hai bảng trả lời hai câu khác nhau.** `AuditLog` ghi việc
**người** làm nên luôn có `actorId`; `up/event` là việc **máy** gặp — `CAMERA_FAULT`,
`STORAGE_FAULT` — và không có actor nào. Trộn chung là đẻ ra một cột `actorId` rỗng ở phân nửa
số dòng, rồi mọi truy vấn phải nhớ lọc nó.

**`DeviceEvent` chống trùng bằng `(deviceId, seq)`, không bằng giờ** (CLAUDE.md §4.3). `up/event`
đi QoS 1, nên broker được phép giao lại một tin đã giao, và listener ghi mỗi lần tin tới.
`device_event.schema.json` vì thế mang `seq`: số nguyên không âm, mỗi kiosk tự đếm tăng dần và
không bao giờ dùng lại một số, kể cả sau khi khởi động lại — dùng lại là server bỏ mất một sự kiện
thật. Kiosk lấy `seq = boot_count << 32 | n`, `n` đếm sự kiện trong một lần khởi động, đúng khuôn
`local_id` nên cũng sống qua lần mất NVS (§6.2.5); số JSON giữ đúng tới 2^53, tức hai triệu lần
khởi động. Server giữ nó ở cột `seq` với unique index `(deviceId, seq)` và ghi bằng
`INSERT … ON CONFLICT DO NOTHING`: bản giao lại không thành dòng thứ hai, không lên feed lần nữa,
không gửi cảnh báo lần nữa.

**`seq` tuỳ chọn, và sự kiện không mang nó vẫn được ghi.** Cột rỗng được, và Postgres coi các
`NULL` là khác nhau trong unique index, nên hai dòng không có `seq` không bao giờ đụng nhau: chúng
được ghi đủ, chỉ là không được chống trùng. Trường phải nằm trong schema vì schema sinh ra
`z.strictObject`, gặp trường lạ là từ chối cả tin; nhưng không bắt buộc, vì bắt buộc là từ chối mọi
tin của firmware không phát nó.

**`Release` mang cả firmware lẫn model vì `ota_manifest.schema.json` có `target` ba giá trị.**
Một bảng riêng cho model thì bản firmware không có chỗ đứng, trong khi hai thứ đi chung đúng một
luồng phát hành và đúng một bản kê khai. `minFwVersion` nằm ở đây vì nó là thuộc tính của bản
phát hành, không phải của thiết bị nhận.

**`FaceTemplate.embedding` là dữ liệu sinh trắc: mã hoá lúc lưu, không bao giờ nằm trong DTO đọc
thường** (§7.5). `templateIdx` đi kèm vì khoá nghiệp vụ là `(employeeId, embeddingVersion, templateIdx)`, và
`enroll_payload.schema.json` đã mang trường ấy sẵn.

**Ba cờ của `AttendanceRecord` là lời khai của máy về hoàn cảnh, không phải trạng thái đồng bộ.**
`attendance_record.schema.json` gửi lên `doorOpened`, `capturedOffline` và `clockUnsynced`; giữ
cả ba vì mỗi cái trả lời một câu mà cột khác không trả lời được. `clockUnsynced` là cái đắt nhất:
nó nói **dấu thời gian của chính bản ghi ấy không dựa trên NTP** — máy vừa mất điện, pin RTC cạn —
nên một bảng công không đánh dấu nó là một bảng công sai giờ mà không ai biết. Một cột "đã đồng
bộ" thì ngược lại là vô nghĩa ở phía máy chủ: bản ghi nằm trong bảng nghĩa là nó đã tới.

**Thiết bị lạ gặp trên broker bị bỏ qua.** Dòng `Device` chỉ sinh ở `POST /devices/register`
(§7.3); gói lên từ một máy chưa `APPROVED`, kể cả máy server chưa từng thấy, bị bỏ kèm log trước
khi tới listener nào (§7.4).

**MQTT topic** (định nghĩa gốc ở `contracts/mqtt_topics.yaml`)

| Topic | Chiều | QoS | Nội dung |
|---|---|---|---|
| `kiosk/{deviceId}/up/attendance` | kiosk → server | 1 | bản ghi chấm công, có `localId` |
| `kiosk/{deviceId}/up/heartbeat` | kiosk → server | 0, retained | uptime, RSSI, heap, fw/model version |
| `kiosk/{deviceId}/up/event` | kiosk → server | 1 | spoof, lỗi phần cứng, cửa mở tay |
| `kiosk/{deviceId}/up/status` (LWT) | broker | 1, retained | `offline` khi mất kết nối |
| `kiosk/{deviceId}/up/enroll` | kiosk → server | 1 | mẫu mặt chụp tại máy cho một lượt ghi danh server đã mở (§7.5) |
| `kiosk/{deviceId}/down/cmd` | server → kiosk | 1 | mở cửa, reboot, đổi cấu hình |
| `kiosk/{deviceId}/down/enroll` | server → kiosk | 1 | thêm/xoá embedding |
| `kiosk/{deviceId}/down/ota` | server → kiosk | 1 | url + sha256 firmware hoặc model |

**`heartbeat` dựng ở tầng nối dây, không ở component nào.** Payload của nó gom số từ khắp nơi:
`fwVersion` ở `esp_app_format`, `rssiDbm` ở `net_wifi`, `bootCount` với `activeSlot` ở
`sys_storage`, ba số heap ở bộ cấp phát, `pendingUplinkCount` ở log chấm công. Không component
nào thấy đủ chừng ấy, và §4.5.4 cấm với ngang hoặc với lên — nên **`main` (L7) dựng payload**,
đúng chỗ duy nhất nhìn được cả hệ.

**Và `sync_task` mang nó, không đẻ task mới.** Một nhịp 30 giây không đáng một task: task rẻ
nhất cũng tốn 4–5 KB RAM nội, mà §6.4 đo còn 17.396 B liền. `sync_task` vốn đã thức mỗi 5 s ở
ưu tiên 2 và đã là đường lên của thiết bị; thêm một phép chia thời gian vào vòng lặp của nó là
xong. Chu kỳ đọc từ `GEN_TOPIC_HEARTBEAT_INTERVAL_S` do `mqtt_topics.yaml` sinh ra, không gõ
lại vào code (§4.9).

**QoS 0 nhưng retained — hai lựa chọn ngược nhau và cả hai đều có lý.** QoS 0 vì một nhịp rơi
sẽ có nhịp khác sau 30 giây: trả giá ack cho một mẫu sắp hết hạn là phí. Retained vì một
subscriber nối muộn cần biết **trạng thái hiện tại ngay**, chứ không phải đợi tới 30 giây mới
biết kiosk còn sống. Hai thuộc tính trả lời hai câu hỏi khác nhau.

**`pendingUplinkCount` là trường đáng giá nhất trong đó.** `status` = `online` chỉ nói kiosk
đang nối; nó không phân biệt được máy đang theo kịp với máy **đang tụt lại**. Một kiosk
`online` mà tồn 900 bản ghi là máy có vấn đề, và không trường nào khác trong heartbeat nhìn
thấy điều đó. Đếm bằng **kích thước file**, không đọc bản ghi: log là lưới 48 B cố định sau
header 32 B và xoay vòng ở 256 KB, nên một `stat` mỗi file là đủ — vài chục lần `stat` mỗi 30
giây, không phải vài trăm lần đọc.

**Server giữ số đo của nhịp sống gần nhất, không giữ chuỗi.** Mỗi nhịp sống ghi đè bảy cột sức khoẻ
của `Device` — `rssiDbm`, `heapFreeBytes` với `heapMinFreeBytes` (RAM nội trống và đáy của nó từ lúc
khởi động), `psramFreeBytes`, `pendingUplinkCount`, `activeSlot`, `bootCount` — cùng `healthAt`, trong
đúng lần ghi vốn đã đặt `lastSeenAt`, nên không thêm lượt ghi nào. Trường nhịp không mang thì cột về
rỗng: số của nhịp cũ đứng cạnh số của nhịp mới là một ảnh ghép, không còn là ảnh chụp. Bản retained
broker phát lại lúc `api` nối không ghi số đo, vì nó có thể cũ cả ngày mà `healthAt` lại nói là vừa
đo. Không giữ lịch sử: trang một máy hỏi *bây giờ máy ra sao*, còn xu hướng heap là việc của bàn đo
(§6.4). Trang một máy vẽ chúng ở thẻ *Sức khoẻ máy* cho `ADMIN`: sóng Wi-Fi, chạy liền bao lâu và
lần khởi động thứ mấy, RAM nội trống cùng đáy, PSRAM trống, số bản ghi chờ gửi, ngăn model, giờ đo, và
vé truy cập (§7.3 bước 5).

**`modelVersion` có đường lui.** §6.2.1 giao nó cho `nvs model/version`, mà chưa đường nào
ghi khoá ấy, nên heartbeat mang **crc32 của header ảnh ở ngăn model đang chạy**
(`model/active_slot`) — trường ấy phủ cả ba `sha256` của ba model nên nó đổi khi bất kỳ model nào đổi.
Một chuỗi rỗng nói dối nhiều hơn một digest: backend cần biết máy đang chạy bộ model nào, và
câu trả lời ấy luôn có sẵn trên chính thiết bị.

**`down/cmd` — ba luật, và cả ba đều vì QoS 1 là "ít nhất một lần".** Broker được phép giao
lại một gói đã giao, nên **lệnh trùng là chuyện bình thường, không phải tấn công**. Kiosk giữ
vòng 8 `cmdId` gần nhất và **bỏ im lặng** cái nào đã chạy; `expiresAt` quá hạn thì từ chối, vì
một `OPEN_DOOR` kẹt trong hàng đợi broker nửa tiếng rồi mới tới là cánh cửa mở cho người đã đi
khỏi.

**Nhưng `expiresAt` bị bỏ qua khi đồng hồ không đáng tin.** `sys_time_source()` nói giờ có từng
được NTP đặt hay không (§6.2.5); chưa thì phép so sánh thời hạn vô nghĩa. Từ chối lệnh trong
trạng thái ấy là khoá cửa điều khiển từ xa đúng lúc cần nó nhất — máy vừa mất điện, pin RTC
cạn, và người quản trị đang cố với tới nó.

**`sync_task` tiêu thụ, với hai nhịp khác nhau.** Nó thức mỗi 250 ms để lệnh không phải đợi,
nhưng **chỉ xả log mỗi 5 s** hoặc khi `q_uplink` nhắc: `svc_sync_drain()` mở con trỏ trên
LittleFS mỗi lần gọi, nên gọi 4 lần mỗi giây là đọc flash 4 lần/giây để hỏi một câu hầu như
luôn có cùng câu trả lời.

**Lệnh nào chạy được là lệnh có sẵn API đã kiểm.** `OPEN_DOOR` (`svc_door_open`),
`REBOOT` (`esp_restart`), `SYNC_TIME` (`sys_time_sync_start`), `SYNC_VOICES` (giương bit `SYNC_VOICES`
cho `ota_task`, §7.8) và `DIAGNOSTICS` — cái cuối phát
ngay một `heartbeat` thay vì đẻ định dạng mới, vì heartbeat **đã là** ảnh chụp sức khoẻ của máy.
`ROTATE_TOKEN` giương bit `RENEW_TICKET` để `ota_task` đổi vé ngay, không chờ tới mốc 7 ngày
(§7.3 bước 5). Hai lệnh còn lại trả `COMMAND_REJECTED` kèm tên việc sẽ mở chúng: `RELOAD_FACEDB`
(chưa có API nạp lại) và `CLEAR_LOGS`. Từ chối có lý do đọc được hơn hẳn im lặng: server biết lệnh
**tới nơi** và biết vì sao không chạy.

**`SET_CONFIG` đổi ngưỡng vận hành, không đổi ngưỡng của model.** Lệnh mang những trường của §4.9 loại
vận hành — độ sáng và âm lượng theo phần trăm, ngôn ngữ, phút chống trùng, cỡ mặt tối thiểu, khoảng
cách "có người" — mỗi trường tuỳ chọn, vắng là giữ nguyên. Ba ngưỡng của model không có chỗ trong hợp
đồng: chúng đi trong ảnh model (§6.2.2), và một ô trên dashboard hạ được `match_min` là một ô mở cửa
cho người lạ. Kiosk kiểm mọi trường với dải của `Kconfig` gieo chúng trước khi ghi trường nào, nên một
trường sai là cả lệnh bị từ chối và máy giữ nguyên cấu hình cũ. Qua kiểm thì ghi NVS (§6.2.1) rồi áp
ngay, không chờ khởi động lại: đèn nền và loa qua chính đường của màn Cài đặt, ngôn ngữ qua
`ui_kiosk_set_language`, chống trùng qua `svc_attendance_set_policy`, cỡ mặt qua `svc_vision`, khoảng
cách qua cổng của `tof_task`. `COMMAND_DONE` mang giá trị máy đang dùng sau lệnh, nên server đọc lại
được thứ kiosk thật sự áp chứ không đoán từ thứ nó đã gửi. Ghi `SET_CONFIG` không chạm `sys.seed_ver`:
lần nâng `APP_SEED_VER` sau vẫn đè các khoá này một lần như §6.2.1 đã nói.

**`SET_ACTIVE_SLOT` là lùi ngăn model bằng tay, đi qua đúng chốt của OTA model.** Kiosk đặt
`model/active_slot`, ghi `sys/last_ota_result` = 1 như lúc vừa cài một ảnh mới, báo `COMMAND_DONE`
rồi khởi động lại; ngăn ấy không nạp được thì đường lùi tự động của §6.2.2 đưa máy về ngăn cũ. Ngăn
đang chạy, hay ngăn không chứa ảnh hợp lệ, bị từ chối trước khi đụng NVS.

**`device_event` phải mọc thêm chỗ để mang kết quả.** `mqtt_topics.yaml` mô tả `up/event` là
"spoof attempts, hardware faults, manual door opens, **command results**" — nhưng schema không
có `cmdId` lẫn loại sự kiện nào cho kết quả lệnh. Đây là hợp đồng **chưa viết xong**, không phải
hợp đồng bị mở rộng: thêm `cmdId` (tuỳ chọn) cùng hai giá trị `COMMAND_DONE` và
`COMMAND_REJECTED` là viết nốt điều nó đã hứa. Không phá vỡ gì vì chưa có ai tiêu thụ.

**`up/event` — người phát chỉ ghi nhận, `sync_task` mới nói.** Nơi phát hiện những tình huống
hợp đồng liệt kê đều **không được phép chờ mạng**: `ai_task` mất khung (`CAMERA_FAULT`) hoặc thấy
`SPOOF`/`UNKNOWN`, `tof_task` đọc lỗi khác timeout (`TOF_FAULT`), `audio_task` không có clip phát
được hoặc phát hỏng (`AUDIO_FAULT`), đường ghi log hỏng (`STORAGE_FAULT`), cùng các sự kiện của
`sync_task`, `ota_task` và `ui_task` (§5.3). Nên chúng bỏ một
bản ghi 88 B vào `q_event` rồi đi tiếp; `sync_task` gắn `deviceId` với `ts` và phát.

**`BOOTED` nói vì sao máy vừa khởi động.** `message` mang số lần khởi động cùng lý do
`esp_reset_reason()` của lần ấy — sụt nguồn, watchdog, crash, `esp_restart`, USB — và dòng log lúc lên
nói cùng câu. `message` còn mang **bước khởi động cuối cùng của lần trước** (`storage`, `models`,
`board`, `lcd`, `camera`… hay `running` khi lần ấy đã lên xong): `app_boot` ghi tên từng bước vào một
biến `RTC_NOINIT_ATTR` trước khi chạy bước ấy, biến sống qua mọi lần reset trừ cắt điện, nên một
`ESP_ERROR_CHECK` hỏng ở bước nào thì lần khởi động lên được kế sau báo đúng bước ấy dù không ai mở
console. Thiếu nó thì một lần sụt áp, một lần crash và một lần nạp lại trông y hệt nhau trên
server, vì coredump đang tắt và console không phải lúc nào cũng có người mở: chiều 17/10 kiosk bàn
tự khởi động lại hai lần mà không ai biết vì đâu. `ts` của nó là lúc `sync_task` phát, sau khi nối
broker, nên nó đến **sau** lượt chấm mà máy vừa lên đã kịp ghi cho người còn đứng trước kính; đọc
giờ của hai thứ ấy là đọc ngược thứ tự.

**Và phải có van, vì lỗi phần cứng thì lặp.** Một camera hỏng sinh sự kiện mỗi 2 giây, tức
1.800 gói mỗi giờ cho đúng một sự thật. Mỗi loại sự kiện vì thế có **khoảng cách tối thiểu
riêng**: 60 s cho nhóm hỏng hóc — đủ để server thấy nó dai dẳng mà không bị ngập — và 2 s cho
`SPOOF_DETECTED` với `UNKNOWN_FACE`, vì hai cái đó là **người**, không phải trạng thái, và hai
lần thử cách nhau 5 giây là hai sự kiện thật. Van đặt ở người phát chứ không ở người gửi: chặn
sớm thì hàng đợi không bao giờ đầy vì một sự thật duy nhất.


**JWT — bốn loại vé**

| Loại | Thời hạn | Nơi lưu | Payload |
|---|---|---|---|
| Access (web) | 15 phút | memory ở frontend | sub, role, sid, employeeId, mfa (đã qua bước mã, §9.4) |
| Vé chờ bước mã (web) | `MFA_CHALLENGE_MINUTES` (10 phút) | memory của trang đăng nhập | sub; ký bằng khoá con của `MFA_KEY`, nên không cửa nào nhận nó làm vé access (§9.4) |
| Refresh (web) | 7 ngày | cookie `httpOnly; Secure; SameSite=Strict` trên domain API | sub, jti (hash lưu DB để revoke) |
| Device token (kiosk) | 90 ngày, xoay vòng | NVS trên ESP32, chưa mã hoá tới khi xong E13-T3 | deviceId, serial, jti (hai vé cấp trong cùng một giây vẫn khác băm, §7.3 bước 5) |

### 4.7 `frontend/` — Next.js trên Vercel

**Stack**: Next.js 16 (App Router) · React 19 · TypeScript · TailwindCSS 4 · Kumo (`@cloudflare/kumo`, trên Base UI) · Phosphor icons · Inter · next-intl · TanStack Query · Zustand · socket.io-client

**Giao diện dựng bằng Kumo, thư viện component của chính dashboard Cloudflare** (MIT). Mốc chủ
repo đặt ra là trông **giống dashboard Cloudflare**, và mốc ấy chỉ đạt trọn bằng chính code của
họ: viết tay theo token thì giống bề ngoài nhưng lệch ở những chỗ nhỏ nhất, như cách toast xếp
chồng, bẫy focus trong hộp thoại, hay nhịp hàng sọc của bảng. Lý do cũ để không lấy shadcn là nó
phát code vào repo rồi mình phải nuôi; lý do ấy không áp vào Kumo, vì Kumo là một gói npm do
Cloudflare nuôi và repo chỉ import. Ba luật đi kèm:

- **Ghim đúng một bản** (`"@cloudflare/kumo": "2.14.0"`, `@phosphor-icons/react` cũng vậy). Kumo
  mới ra từ 10/2025 và lên bản liên tục; nâng bản là một commit có chủ đích, đọc CHANGELOG rồi
  build lại, không để `^` tự kéo.
- **Chỉ token ngữ nghĩa của Kumo** (`bg-kumo-base`, `text-kumo-subtle`, …): không màu Tailwind
  thô, không biến thể `dark:`, vì sáng tối do `light-dark()` của Kumo lo. Icon chỉ Phosphor, một
  bộ cho cả app.
- **Không mang nhãn hiệu Cloudflare**: không `CloudflareLogo`, không màu cam thương hiệu
  `#f6821f`, không font thương mại của cloudflare.com. Chữ là Inter (OFL), nạp qua `next/font`
  cùng bộ ký tự tiếng Việt.

`components/ui/` vì thế **không viết lại primitive nào Kumo đã có**. Trang import thẳng `Button`,
`Input`, `Select`, `Checkbox`, `Switch`, `DatePicker`, `Combobox`, `Table`, `Tabs`, `LayerCard`,
`LayerDialog`, `Badge`, `Banner`, `Empty`, `Breadcrumbs`, `DropdownMenu`, `Toolbar` từ
`@cloudflare/kumo`, không qua lớp bọc nào. Ô chọn là `Select` của Kumo với bảng lựa chọn nổi,
không phải `<select>` của hệ điều hành; ô nhập mang nhãn, gợi ý và lỗi qua chính prop của nó.
`LayerDialog` là hộp thoại duy nhất: nó tự thành tấm trượt từ đáy trên điện thoại, nên §9.21.2
không cần component riêng. `components/ui/` chỉ giữ những thứ Kumo không có hoặc phải buộc vào
quy ước của repo:

| File | Giữ gì | Vì sao Kumo không đủ |
|---|---|---|
| `page.tsx` | đầu trang và bố cục hai cột có cột phải dính; khuôn thẻ của hai trang chủ (`HomeCard`, `AllClear`, `CardTabs`) | đầu trang và bố cục là hai *block* `PageHeader` và `ResourceListPage` của Kumo: Kumo phát block để repo chép về và giữ, không phát trong gói. `Tabs` của Kumo là một hàng cao 36 px (`h-9`), còn thẻ trang chủ hẹp cần lưới nút 44 px (§9.21.2) |
| `choice-field.tsx` | một ô chọn một mục của danh mục có ô tìm: phòng ban, chức danh, pháp nhân, các lựa chọn của mẫu hồ sơ | `Combobox` của Kumo lọc theo nhãn của mục; một mục danh mục phải tìm được theo cả mã lẫn tên, gấp dấu bằng đúng `fold` của ô tìm toàn cục (`lib/format.ts`), và mọi ô chọn danh mục phải tìm cùng một cách |
| `pill.tsx` | bốn tông trạng thái của §9.12 luật 2 ánh xạ lên `Badge` | tông là quy ước của repo, `Badge` có mười bảy màu |
| `notify.ts` | một hook báo kết quả thao tác bằng toast | buộc mã lỗi API vào `lib/fault.ts` |
| `month-picker.tsx` | chọn một tháng bằng một control | Kumo có chọn ngày và chọn khoảng, không có chọn tháng |
| `filter-bar.tsx` | bộ lọc: `Toolbar` trên máy tính, một nút mở `LayerDialog` trên điện thoại | §9.21.1 đòi bộ lọc thành tấm trượt ở màn hẹp |
| `password-field.tsx` | ô mật khẩu có nút hiện chữ, dùng ở ba cửa đăng nhập | `SensitiveInput` của Kumo kèm nút sao chép, sai với một mật khẩu đang gõ |
| `person-picker.tsx` | một ô tìm người đang làm theo mã hoặc tên, dùng ở mọi chỗ phải chọn một người | `Combobox` của Kumo không biết hỏi `/employees`; năm màn chọn người phải ra cùng một ô, cùng cách tìm |
| `date-field.tsx` | một ô chọn ngày: lịch của Kumo trong popover trên máy tính, ô ngày của hệ điều hành trên điện thoại | `DatePicker` của Kumo chỉ là tấm lịch, không kèm ô nhập, nút mở hay popover |
| `optional.tsx` | nhãn của ô không bắt buộc, kèm "(không bắt buộc)" theo tiếng của người dùng | Kumo 2.14 in cứng chữ tiếng Anh "(optional)" cho `required={false}` và không có khoá dịch cho nó |
| `theme-toggle.tsx`, `bottom-bar.tsx`, `failed.tsx` | sáng tối theo `lib/theme.ts`; nút chính neo đáy cửa sổ ở chân cột nội dung (§9.12, §9.21.2); `Banner` lỗi có nút thử lại theo chữ của catalogue | nối vào `lib/` hoặc catalogue của repo |

```
frontend/
├── app/
│   ├── globals.css
│   ├── providers.tsx                 # QueryClient dựng một lần mỗi phiên trình duyệt
│   └── [locale]/                     # ★ vi | en — mọi route nằm dưới đây
│       ├── layout.tsx                # layout gốc: <html lang={locale}> + provider
│       ├── page.tsx                  # gốc: đưa thẳng mỗi vai về trang chủ của nó
│       ├── error.tsx                 # ★ §9.21.6 — trang lỗi của hệ, có thử lại và về trang chủ
│       ├── not-found.tsx             # ★ §9.21.6 — trang "không có địa chỉ này" của hệ, đúng thứ tiếng
│       ├── [...rest]/page.tsx        # địa chỉ không route nào nhận → not-found ở trên, không phải của Next
│       ├── (auth)/{layout.tsx, {login, set-password, forgot-password, change-password, not-me}/page.tsx}
│       │                                 # ★ §9.4 — một liên kết dùng một lần phục vụ
│       │                                 #   cả lần đặt đầu lẫn lần quên. Cả năm cửa
│       │                                 #   đứng ngoài vỏ dashboard: mỗi cửa kết thúc
│       │                                 #   bằng một phiên mới, và đổi mật khẩu đóng
│       │                                 #   cả phiên đang mở chính nó (§9.23). layout
│       │                                 #   giữ một thẻ đặt giữa màn cho cả năm. login
│       │                                 #   đi tiếp bước mã hoặc lần ghi danh khi vai
│       │                                 #   thuộc MFA_ROLES (§9.4), vẫn trong một trang;
│       │                                 #   not-me là nút "Không phải tôi" của thư
│       │                                 #   mật khẩu vừa đổi
│       └── (dashboard)/
│           ├── layout.tsx            # sidebar + guard
│           ├── overview/page.tsx     # §9.10 — việc chờ, việc của bàn, hôm nay
│           ├── employees/{page.tsx, [id]/page.tsx, new/page.tsx}
│           ├── attendance/{page.tsx, [id]/page.tsx}  # [id] là nhân viên: lịch sử của họ
│           ├── devices/{page.tsx, [id]/page.tsx}      # online, OTA, log
│           ├── shifts/page.tsx  ├── reports/page.tsx  ├── settings/page.tsx
│           │                                          # ── §9 quản trị nhân sự ──
│           ├── me/{page.tsx, attendance/, requests/, payslips/, shifts/, letters/, profile/}
│           ├── approvals/page.tsx                     # hộp chờ duyệt của MANAGER
│           ├── org/page.tsx                           # cây tổ chức — một màn hình, vì
│           │                                          #   thêm, đổi tên và chuyển nhánh đều
│           │                                          #   là bốn động từ của một tài nguyên;
│           │                                          #   tách đôi thì phải đổi trang giữa
│           │                                          #   lúc thêm và lúc sửa (§9.15)
│           ├── leave/{page.tsx, [id]/page.tsx}        # sổ đơn từ, mọi loại mọi trạng thái
│           ├── timesheet/page.tsx                     # bảng công tháng, sửa có vết
│           ├── holidays/page.tsx                      # ★ §9.15 — lịch nghỉ lễ; nó là đầu
│           │                                          #   vào của bảng công, không thuộc
│           │                                          #   cây tổ chức (Holiday không có
│           │                                          #   departmentId, chỉ legalEntityId)
│           ├── payroll/{page.tsx, [periodId]/page.tsx}
│           ├── policy/page.tsx                        # giảm trừ, tỷ lệ, biểu thuế
│           ├── {job-titles, legal-entities, allowances}/page.tsx
│           │                                          # ★ §9.3 — danh mục người dùng tự nuôi:
│           │                                          #   chức danh, pháp nhân, loại phụ cấp
│           ├── leave-types/page.tsx                   # ★ §9.15 — loại phép: số ngày một
│           │                                          #   năm và số ngày chuyển tiếp. Sửa
│           │                                          #   được trên màn hình, vì gieo lại
│           │                                          #   seed không phải một đường quản trị
│           ├── assets/page.tsx                        # ★ §9.16 — sổ tài sản, cấp và thu
│           ├── onboarding/page.tsx                    # ★ việc nhận/nghỉ việc chưa xong
│           ├── audit/page.tsx                         # ★ §9.24 — nhật ký kiểm toán
│           ├── users/page.tsx                         # ★ §9.4 — tài khoản và vai
│           ├── documents/page.tsx                     # ★ §9.16 mục 9 — phát hành và hồ sơ thiếu
│           ├── me/documents/page.tsx                  # ★ bản phải đọc, và ký nhận đúng bản
│           └── notifications/{page.tsx, open/[id]/page.tsx}
│                                                      # ★ §9.21.4 — mọi tin và việc của tôi, tìm,
│                                                      #   lọc, đánh dấu nhiều dòng; open/[id] là cửa
│                                                      #   tin đẩy và thư trỏ tới: đánh dấu đã đọc
│                                                      #   rồi chuyển tới đúng bản ghi
├── messages/{vi.json, en.json}       # ★ catalogue — vi.json là nguồn kiểu (§3.1 CLAUDE.md)
├── i18n/
│   ├── routing.ts                    # danh sách locale + locale mặc định
│   ├── navigation.ts                 # Link và useRouter có mang locale
│   └── request.ts                    # nạp catalogue cho phía server
├── public/
│   ├── {favicon.ico, logo.svg}
│   ├── manifest.webmanifest          # ★ cài được từ trình duyệt, chạy toàn màn hình
│   ├── icon-{192,512}.png            # ★ biểu tượng màn hình chính
│   ├── icon-maskable.png             # ★ cùng dấu, chừa lề an toàn cho launcher cắt tròn
│   ├── apple-touch-icon.png          # ★ 180 px, nền kín: iOS tự bo góc
│   ├── badge.png                     # ★ bản một màu cho thanh thông báo
│   ├── .well-known/assetlinks.json   # ★ dấu khoá ký của app Android, để Chrome tin nó là của domain (§9.21.7)
│   ├── sw.js                         # ★ service worker — vỏ ứng dụng và lần đọc gần nhất
│   └── sw-words.js                   # ★ SINH RA bởi tools/gen_sw_words.py từ messages/ — chữ màn khoá
│                                     #   của từng loại tin, KHÔNG sửa tay (§9.21.4)
├── components/
│   ├── ui/{page.tsx, pill.tsx, notify.ts, month-picker.tsx, filter-bar.tsx,
│   │       password-field.tsx, person-picker.tsx, choice-field.tsx, date-field.tsx, optional.tsx, theme-toggle.tsx,
│   │       bottom-bar.tsx, failed.tsx, skeleton.tsx}
│   │                                 # ★ chỉ thứ Kumo không có (bảng ngay trên cây)
│   │                                 #   ★ §9.12 luật 2 — pill giữ bốn tông trạng thái,
│   │                                 #   khai một chỗ cho cả tám phân hệ. Tiền không có
│   │                                 #   primitive: nó là hàm ở lib/format.ts
│   ├── nav/{sidebar.tsx, tab-bar.tsx, top-bar.tsx, section-bar.tsx, breadcrumb.tsx,
│   │        account-menu.tsx, waiting-count.ts}
│   │                                 # ★ rộng thì thanh bên, hẹp thì tab đáy; thanh tab
│   │                                 #   phụ nối các trang anh em của một mục (§9.15);
│   │                                 #   số đơn đang chờ là một hook dùng chung
│   ├── tables/{data-table.tsx, card-list.tsx}        # ★ một định nghĩa cột, hai hình thức
│   ├── forms/employee-form.tsx
│   ├── employees/{contracts.tsx, pay.tsx, assets.tsx, checklist.tsx, files.tsx,
│   │              offboard.tsx, shifts.tsx, bulk.tsx, import.tsx}
│   │                                 # ★ một tab hay một thẻ của hồ sơ một người, đọc và ghi;
│   │                                 #   bulk.tsx là thanh chọn của danh bạ và bốn việc làm
│   │                                 #   trên nhiều người một lúc (§9.20); import.tsx là xuất,
│   │                                 #   tải mẫu và nhập danh bạ, chạy thử rồi mới ghi (§9.20)
│   ├── requests/{request-card.tsx, request-form.tsx, inbox-preview.tsx, queues.tsx}
│   │                                 # ★ §9.10 — năm việc chờ cũ nhất, quyết ngay tại
│   │                                 #   chỗ; trang chủ nào cũng dùng đúng một bản;
│   │                                 #   queues.tsx là bảng và tấm xem của từng hàng đợi,
│   │                                 #   dùng chung cho hộp và cho sổ đơn từ (§9.15)
│   ├── search/global-search.tsx      # ★ §9.20 — một ô ra người, phòng ban, đơn, phiếu
│   ├── devices/release-notes.tsx     # ★ §7.7 — câu tóm tắt và ghi chú của một bản phát hành,
│   │                                 #   dùng chung cho trang Thiết bị và trang một máy
│   ├── devices/kiosk-commands.tsx    # ★ §4.6 — khối Lệnh của trang một máy: nút lệnh, form
│   │                                 #   đổi cấu hình, hộp đổi ngăn model, lệnh gần đây với
│   │                                 #   trạng thái và câu kết quả theo ngôn ngữ người xem
│   ├── devices/kiosk-health.tsx      # ★ §4.8 — thẻ Sức khoẻ máy của trang một máy: số đo
│   │                                 #   của nhịp sống gần nhất và vé truy cập đang giữ
│   ├── notifications/{bell.tsx, notice-list.tsx, notice-row.tsx, notice-prefs.tsx,
│   │                  push-switch.tsx, push-devices.tsx, kinds.ts}
│   │                                 # ★ §9.21.4 — kinds.ts là bảng tra mỗi loại: biểu tượng, câu,
│   │                                 #   đường mở, Record phủ kín NoticeKind; notice-row là một dòng
│   │                                 #   dùng chung cho chuông và trang; push-devices là các máy đang
│   │                                 #   nhận đẩy, gỡ từng máy
│   ├── documents/{document-reader.tsx, file-gaps.tsx}   # ★ §9.16 mục 9
│   ├── auth/{code-field.tsx, authenticator-setup.tsx, backup-codes.tsx, two-step.tsx}
│   │                                 # ★ §9.4 — xác minh hai bước: ô mã sáu số hoặc mã dự phòng,
│   │                                 #   mã QR vẽ ngay trên trình duyệt bằng `uqr` (khoá không rời
│   │                                 #   trang), mười mã dự phòng hiện một lần, và thẻ ở Cài đặt
│   └── payroll/{payslip-view.tsx, run-progress.tsx, dispute-card.tsx, settlement-sheet.tsx,
│                bonus-sheet.tsx}     # ★ số tiền của lượt thưởng, nhập trước khi chạy
│                                     # ★ §9.17 mục 11 — một thẻ khiếu nại, hai phía đọc
├── lib/
│   ├── env.ts                        # ★ zod — NƠI DUY NHẤT đọc process.env (§4.9)
│   ├── api.ts                        # axios + interceptor tự refresh khi 401
│   ├── ws.ts                         # socket.io /feed, và xoá cache query theo tin
│   ├── auth.ts                       # kho phiên zustand, vai đọc từ token, cookie dấu `signed` (§9.12)
│   ├── history.ts                    # ★ §9.12 — lùi/tiến không mở trang phiên không được xem
│   ├── outbox.ts                     # ★ §9.21.3 luật 2 — đơn chưa gửi, IndexedDB
│   ├── cn.ts                         # gộp class Tailwind, lớp sau thắng lớp trước
│   ├── fault.ts                      # ★ mã lỗi API → câu; NƠI DUY NHẤT làm việc đó
│   ├── nav.ts                        # ★ điều hướng theo vai; khoá ràng kiểu vào vi.json
│   ├── url-state.ts                  # ★ tìm, lọc, sắp của một danh sách nằm trên query string
│   ├── theme.ts                      # ★ cookie để server vẽ đúng lần đầu: sáng tối, thanh bên, trang chủ, ngôn ngữ đã chọn
│   └── format.ts                     # ★ tiền, giờ công, ngày — số nào cũng kèm đơn vị
├── types/
│   ├── generated/                    # ★ sinh từ contracts/schema — commit, KHÔNG sửa tay
│   └── messages.d.ts                 # ★ khai Messages = typeof vi.json, chốt en.json đủ khoá
├── .env.example                      # ✅ commit — mọi biến, giá trị giả
├── .env.local                        # ❌ gitignore — giá trị thật
├── proxy.ts                          # `/` → trang chủ lần trước; dấu `signed` → form hay trang chủ
└── next.config.ts
```

**`components/` chia theo miền nghiệp vụ, không chia theo hình dạng.** Một thư mục `cards/` gom
mọi thứ có viền bo góc lại với nhau chỉ nói được rằng chúng trông giống nhau, và ngày thẻ đơn
từ cần thêm nút duyệt thì người sửa phải đọc cả thẻ thiết bị lẫn thẻ nhân viên để biết mình có
làm vỡ cái nào không. `requests/`, `payroll/`, `search/` đứng riêng vì chúng đổi cùng nhịp với
đúng một module backend; `ui/` là ngoại lệ duy nhất được chia theo hình dạng, vì primitive
không thuộc miền nào.

**Một định nghĩa cột, hai hình thức hiển thị.** `tables/data-table.tsx` và `tables/card-list.tsx`
nhận **cùng một mảng cột**: bảng vẽ chúng thành hàng, danh sách thẻ vẽ ba cột đầu thành một
thẻ và giấu phần còn lại sau một lần chạm (§9.21.1). Viết hai bộ cột riêng cho hai bề ngang là
cách chắc chắn để tháng sau cột *Đi muộn* có trên máy tính mà không có trên điện thoại — thứ
người dùng đọc là **thiếu số liệu**, không phải thiếu một cột.

**Thanh điều hướng cũng có hai hình thức, và chúng đọc chung `lib/nav.ts`.** Màn rộng dựng
`nav/sidebar.tsx` trên `Sidebar` của Kumo; màn hẹp dựng `nav/tab-bar.tsx` với tối đa năm mục lấy
từ chính danh sách ấy, vì thanh bên 260 px nuốt mất hai phần ba bề ngang điện thoại. Thanh tab
phụ `nav/section-bar.tsx` và vệt điều hướng cũng đọc chính bảng ấy (§9.15). Nhiều file, một
nguồn: thêm một trang là sửa `lib/nav.ts`, không phải nhớ ra còn một chỗ thứ hai.

**Thanh bên dính theo khung nhìn, trang cuộn bằng cửa sổ.** Cuộn trong một hộp `overflow` riêng
thì iOS mất thanh địa chỉ tự thu và cử chỉ kéo để tải lại, nên trang vẫn cuộn bằng cửa sổ, và
thanh bên tự ghim `sticky top-0 h-svh`. Thiếu dòng ấy thì thanh bên trôi theo trang và để lại
một khoảng trống dưới đáy.

**Service worker viết tay, không dùng thư viện sinh sẵn.** Bộ sinh precache liệt kê từng file
băm của bản build, nên mỗi lần build lại là một danh sách mới và một lớp công cụ nữa phải nuôi.
Ở đây chỉ cần ba quy tắc, và ba quy tắc thì đọc hết trong một phút:

| Loại yêu cầu | Cách xử lý | Vì sao |
|---|---|---|
| `/_next/static/*` | **Cache trước**, không hỏi mạng | Tên có băm nội dung, nên bản cũ không bao giờ sai |
| Điều hướng trang | **Mạng trước**, hỏng thì lấy bản đã lưu | Mất mạng trong hầm gửi xe vẫn mở được trang, không ra trang lỗi trình duyệt |
| `GET` tới API | **Mạng trước**, hỏng thì lấy bản đã lưu, **trong ngăn của chính tài khoản** gửi request (tên ngăn theo `sub` của access token) | §9.21.3 luật 1: thứ đã xem phải xem lại được — phiếu lương gần nhất, số dư phép. Ngăn theo tài khoản vì khoá của Cache Storage là URL, còn token thì không nằm trong khoá: thiếu ngăn là máy dùng chung trả phiếu lương của người trước cho người sau. Đăng xuất thì trang bảo service worker xoá mọi ngăn đọc |

**Không cache `POST`.** Một đơn gửi lúc mất mạng phải **xếp hàng và nói rõ là đang chờ**
(§9.21.3), chứ không được lặng lẽ trả về một phản hồi cũ làm người gửi tưởng đã xong.

**Mã lỗi thành câu ở đúng một chỗ.** CLAUDE.md §3.1 luật 2 nói backend phát mã chứ không phát câu; hệ
quả là frontend phải có chỗ đổi mã thành câu, và chỗ ấy là `lib/fault.ts` cùng nhánh `errors`
của catalogue. Trước khi có nó, biểu mẫu đơn từ phải **dò chuỗi tiếng Anh** trong `message` để
đoán chuyện gì xảy ra — đổi một chữ trong câu lỗi là hỏng một nhánh xử lý mà không ai biết, và
nửa số lỗi rơi vào câu chung chung "Không xong được".

**Cỡ chạm chỉ đổi dưới ngón tay, không đổi cỡ đang dùng.** Control cỡ thường của Kumo cao 36 px,
đúng cho chuột, vì con trỏ chính xác tới từng điểm ảnh. Ngón tay thì không, nên §9.21.2 đòi
44 × 44 px. Kumo không có cỡ ấy, nên `globals.css` nâng chiều cao tối thiểu của nút và ô nhập
dưới `pointer: coarse`, chứ không nâng cho tất cả. Nâng tất cả thì mọi bảng dày thêm gần một phần
năm trên màn hình người dùng đang dùng chuột, đổi lấy một lợi ích họ không nhận được.

**Danh sách của một ô rộng đúng bằng ô ấy.** `Select` và `Combobox` của Kumo mở danh sách rộng ít
nhất bằng ô, nhiều nhất tới mép cửa sổ, nên một dòng dài — tên phòng ban kèm mã, câu báo danh mục
còn trống — đẩy danh sách lòi sang cột bên cạnh và ra ngoài hộp thoại. Kumo không cho đặt lớp lên
danh sách của `Select`, nên `globals.css` chặn bề rộng ấy một lần cho mọi danh sách mở từ một ô:
không rộng hơn ô, dòng dài thì xuống dòng hoặc cắt bằng dấu ba chấm trong đó. Danh sách của một bộ
lọc trên thanh công cụ (§9.12) thì được rộng hơn nút mở nó, vì nút ấy chỉ vừa chữ "Mọi người" còn
danh sách phải đọc được tên phòng ban kèm số đếm; mỗi dòng của nó mang dấu riêng để luật chừa ra.

**Bản ghi chấm công có đường đọc riêng, không chỉ có bản tổng hợp.** `GET /reports/attendance`
trả số lượt theo người — đủ cho biểu đồ và bảng công, **không đủ để tra một lượt**. Nên
`attendance` của backend có controller riêng trả chính các bản ghi, lọc theo người, theo máy và
theo khoảng, phân trang chặn ở 200 dòng. Thiếu nó thì một lượt chấm công chỉ nhìn thấy được
đúng một lần, lúc nó chạy qua feed realtime, và sau đó không ai tra lại được — trong khi dữ
liệu vẫn nằm nguyên trong bảng. Hai chỉ mục `@@index([employeeId, ts, id])` và `@@index([ts, id])` của
`AttendanceRecord` (§4.6) có sẵn cho đúng hai phép lọc này; `id` đứng cuối để con trỏ phân trang có thứ
tự toàn phần khi hai lượt trùng giây.

**Locale nằm trên URL chứ không nằm trong cookie.** Giá phải trả là mọi route thụt vào một cấp
và mọi `<Link>` phải đi qua `i18n/navigation.ts`; đổi lại, một link gửi cho người khác mở ra
đúng thứ tiếng người gửi đang thấy, và trang render sẵn ở phía server đã đúng ngôn ngữ ngay
lần vẽ đầu — cookie thì server không biết trước, nên hoặc chớp một nhịp tiếng sai hoặc phải bỏ
render sẵn. `proxy.ts` đẩy `/` về `/vi` để địa chỉ trần vẫn mở được, và thẳng tới trang chủ máy
ấy mở lần trước khi có cookie `home` (§9.21.6); theo cookie `signed` nó đưa trình duyệt đã đăng
xuất tới form và trình duyệt đã đăng nhập ra khỏi form, trước khi vẽ (§9.12) — tên file là quy ước
Next 16 đặt cho thứ vẫn gọi là middleware, chạy trong chính tiến trình Next; lớp proxy thật
của hệ là Traefik ở §4.8, hai thứ không dính nhau.

**Ngôn ngữ chọn tay chỉ giữ nút lùi và tiến.** Bấm đổi ngôn ngữ ghi thêm cookie `lang`. Cookie
ấy không quyết định trang vẽ bằng thứ tiếng nào — URL quyết — mà chỉ quyết định lịch sử: một mục
lùi hay tiến tới mang thứ tiếng khác thì được mở bằng thứ tiếng đã chọn. Mục còn trong cùng
document thì lớp chặn lịch sử của §9.12 dịch nó trước khi router vẽ; mục phải tải lại từ server
thì một đoạn script trong `<head>` chuyển nó, trước khi vẽ, khi lượt tải là lượt lùi hay tiến. Cookie
`NEXT_LOCALE` của next-intl không làm được việc này: nó chạy theo URL vừa mở, kể cả URL mà nút
lùi vừa mở lại.

**Không có `app/layout.tsx`.** Layout gốc là `app/[locale]/layout.tsx`, vì `<html lang>` phải
mang đúng mã ngôn ngữ đang hiện: một layout đứng trên `[locale]` thì chưa biết locale, nên nó
chỉ có thể ghi cứng một giá trị và sẽ khai sai với nửa số người dùng — trình đọc màn hình chọn
giọng theo thuộc tính ấy.

**`vi.json` là nguồn kiểu, `en.json` là bản phải theo.** `types/messages.d.ts` khai
`Messages = typeof vi.json` để gọi sai khoá là lỗi ngay tại chỗ gọi; còn việc `en.json` có đủ
khoá hay không thì `i18n/request.ts` chốt bằng một phép so tập khoá hai chiều — thiếu một khoá
hoặc thừa một khoá đều không biên dịch được, và thông báo lỗi gọi thẳng tên khoá (CLAUDE.md §3.1 luật 1).

**`npm run typecheck` xoá `tsconfig.tsbuildinfo` trước khi chạy, và đó không phải thói quen
thừa.** `incremental` của TypeScript **không** theo dõi nội dung file `.json`, nên lượt chạy
nóng sai cả hai chiều — đo 20/09: nó bỏ qua khoá vừa bị xoá khỏi `en.json`, rồi sau khi khoá
được trả lại vẫn tiếp tục báo thiếu, tức vừa âm tính giả vừa dương tính giả. Bỏ hẳn
`incremental` không được vì `next build` tự ghi lại nó vào `tsconfig.json`, nên chỗ sửa nằm ở
chính lệnh kiểm. Một lượt kiểm lạnh tốn 0,25 s, nên không mất gì.

**Biến môi trường của frontend là công khai.** Mọi thứ có tiền tố `NEXT_PUBLIC_` đi thẳng vào
bundle mà trình duyệt tải về. Không bao giờ đặt secret ở đó — không JWT ký, không khoá MinIO,
không mật khẩu broker. Frontend đọc năm biến, khai một lần ở `lib/env.ts`:

| Biến | Ví dụ | Công khai được không |
|---|---|---|
| `NEXT_PUBLIC_API_URL` | `https://api.example.com` | Được, chỉ là địa chỉ |
| `NEXT_PUBLIC_WS_URL` | `wss://api.example.com` | Được |
| `NEXT_PUBLIC_VAPID_PUBLIC_KEY` | khoá công khai VAPID | Được: nó chỉ cho trình duyệt đăng ký nhận tin đẩy, không cho gửi |
| `NEXT_PUBLIC_APP_TIMEZONE` | `Asia/Ho_Chi_Minh` | Được; phải trùng `APP_TIMEZONE` của api (§9.8) |
| `NEXT_PUBLIC_ANDROID_APK_URL` | để trống là bản phát hành mới nhất trên GitHub | Được |

Thứ cần bí mật thì gọi vòng qua Route Handler chạy trên server của Next, không nhúng vào client.

### 4.8 `deploy/` — Docker trên VPS

```
deploy/
├── docker-compose.yml  ├── docker-compose.prod.yml  ├── .env.example
├── deploy.sh                              # ★ CD: lệnh duy nhất khoá SSH của GitHub chạy được
├── traefik/{traefik.yml, dynamic.yml}     # TLS tự động Let's Encrypt
│         · cloudflare-only.sh                           # ★ tường lửa 80/443 khi có Cloudflare (§7.2)
├── emqx/{emqx.conf, acl.conf, gen_certs.sh, certs/}   # listener MQTTS, auth và ACL
├── postgres/{init.sql, postgresql.conf, archive.conf, pg_hba.conf}   # ★ WAL liên tục, cửa sao chép cho bản gốc
├── mfa-reset.sh                           # ★ cửa thoát hiểm của bước mã: đặt lại một tài khoản, có audit (§9.4 luật 8)
├── watch.sh                               # nghe mọi topic `up/` của đội máy bằng tài khoản svc-ops (§7.4)
└── backup/{Dockerfile, backup.sh, restore-drill.sh, wal-push.sh, pg-start.sh}   # ★ §9.22.2
              · offsite.sh                                       # ★ bản sao ngoài máy, luật 3
              · retention.sh                                     # ★ §9.22.7
              · table-growth.sh                                  # ★ §9.22.5
```

CI **không** nằm ở đây — workflow ở `/.github/workflows/`, vì GitHub Actions chỉ đọc đúng chỗ đó.

| Service | Image | Cổng | Ghi chú |
|---|---|---|---|
| `traefik` | traefik:v3 | 80, 443, 8883 | TLS tự động, reverse proxy, TCP passthrough cho MQTTS. Tài khoản ACME không kèm email: file cấu hình tĩnh không thay biến môi trường, và Let's Encrypt đã thôi gửi mail nhắc hết hạn từ 06/2025 |
| `api` | `ghcr.io/dovanviet04112004/cckiosk-api:<sha>` — build trên GitHub Actions; máy dev build từ `backend/` | 3000 (nội bộ) | NestJS. Router Traefik của nó là `Host(api) && !PathRegexp((?i)^/mqtt)`, không phân biệt hoa thường: `/mqtt/auth` chỉ để EMQX gọi trong mạng compose (§7.4). Volume `releases` giữ file các bản phát hành (§7.7) |
| `postgres` | `kiosk-backup:local` — postgres:16-alpine cộng `age`, `zstd`, `rclone`, build từ `backup/` | 5432 (nội bộ) | volume `pgdata`. `archive_command` chạy **trong chính container này, dưới user `postgres`**, nên nó phải có `age` và `zstd`, và phải ghi được `backups/wal/`. Volume `backups` mount ra thuộc `root`, nên entrypoint là `pg-start.sh`: giao `wal/` cho `postgres` rồi mới gọi entrypoint gốc. Thiếu một trong ba thứ thì mọi segment đẩy hỏng, postgres giữ lại hết và đĩa đầy dần — đo 24/09: hỏng quyền 1.759 lần trong 9,5 giờ, `pg_wal` lên 1,1 GB. `pg_hba.conf` nằm trong repo và mở đúng một cửa thêm: kết nối sao chép có mật khẩu từ mạng compose, cho bản gốc của `backup` |
| `redis` | redis:7-alpine | 6379 (nội bộ) | BullMQ |
| `emqx` | emqx/emqx:6.3.1 | 8883, 18083 **nội bộ** | auth hai tầng: bảng nội bộ cho `svc-*`, rồi hỏi `api` qua HTTP cho kiosk; ACL là file theo username (§7.4); dashboard không ra ngoài |
| `minio` | quay.io/minio/minio | 9000 (nội bộ) | bucket `releases` giữ ảnh firmware và gói model (§7.7), bucket `voices` giữ clip giọng đọc tên (§7.8); `api` vào qua `common/storage/object-store.ts`. Không vào bản sao lưu đêm: clip sinh lại được, release phát hành lại được từ tag và máy train. |
| `backup` | `kiosk-backup:local`, chạy cron | — | mỗi đêm: hai bản logic, một bản gốc vật lý, dọn chuỗi quá hạn, ghi `ops.backup_run` (§9.22.2); mỗi 5 phút: chép file mới sang kho ngoài máy (luật 3) |

Frontend **không nằm trong Docker** — deploy thẳng lên Vercel, và chạy dưới **`app.<domain>`**
(hiện là `app.cckiosk.io.vn`) chứ không dưới `*.vercel.app`. Cookie refresh đặt trên
`api.<domain>`. `io.vn` nằm trong Public Suffix List, nên `app.` và `api.` là **cùng một site** và
cookie ấy là cookie bên thứ nhất. Dưới `*.vercel.app` nó thành cookie bên thứ ba: Safari chặn mặc
định, và người dùng iPhone — thiết bị chính của cổng nhân viên (§9.21) — bị đăng xuất mỗi lần tải
lại trang. Vercel giữ ba biến: `NEXT_PUBLIC_API_URL=https://api.<domain>`,
`NEXT_PUBLIC_WS_URL=wss://api.<domain>`, và `NEXT_PUBLIC_VAPID_PUBLIC_KEY` — nửa công khai của
cặp khoá thông báo đẩy (§9.21.4). `NEXT_PUBLIC_APP_TIMEZONE` chỉ cần đặt khi công ty không ở
`Asia/Ho_Chi_Minh`, và khi ấy bằng đúng `APP_TIMEZONE` của `api` (§9.8). Phía `api`, `CORS_ORIGIN` và `APP_PUBLIC_URL` trỏ
`https://app.<domain>`, còn `VAPID_PUBLIC_KEY`, `VAPID_PRIVATE_KEY`, `VAPID_SUBJECT` đi từ `.env`
của VPS vào container như mọi secret khác; nửa riêng không bao giờ rời VPS. Thiếu khoá thì `api`
vẫn chạy và chỉ tắt thông báo đẩy, nên lỗi quên chuyển biến này không tự lộ ra lúc khởi động. DNS có thêm một bản ghi `CNAME app` về địa chỉ Vercel đưa.

**Triển khai liên tục: push lên `main` là lên VPS, nhưng chỉ khi test qua.** `deploy.yml` chạy
khi push lên `main` chạm `backend/`, `contracts/`, `deploy/` hoặc chính hai workflow, và chạy tay
được trên một nhánh (`workflow_dispatch`). Lùi về một bản cũ là **chạy lại lượt deploy của commit
ấy** trong tab Actions: test chạy lại trên đúng commit đó, image dựng lại từ cache, `deploy/` cũng
về đúng bản của nó. Ba job nối nhau, job sau chỉ chạy khi job trước xanh:

| Job | Chạy ở | Làm gì |
|---|---|---|
| `test` | GitHub | gọi lại `backend.yml` (`workflow_call`), đủ Postgres + Redis + EMQX như CI. Không qua test thì không có gì rời repo |
| `image` | GitHub | build `backend/Dockerfile`, đẩy `ghcr.io/dovanviet04112004/cckiosk-api` với hai tag `<sha>` và `latest`, bằng `GITHUB_TOKEN` quyền `packages: write` |
| `ship` | VPS | SSH vào `deploy@` bằng khoá riêng, chạy `deploy/deploy.sh <sha>` |

`backend.yml` không tự chạy khi push lên `main` nữa, vì `deploy.yml` đã gọi nó; nhánh khác và
pull request vẫn chạy như cũ. Một lần push chạy test đúng một lần.

**Build ở GitHub, VPS chỉ kéo về.** Đo 24/09 trên chính VPS 1 vCPU / 2 GB: build image `api` mất
3,5 phút, đỉnh **1.250 MB RAM** cộng swap, trong khi cả stack lúc chạy chỉ ~390 MB (api 128 MB,
emqx 104, minio 81, postgres 40, traefik 26, redis 5). Build ngay trên máy phục vụ là đem đỉnh ấy
chồng lên các dịch vụ đang chạy, đúng lúc cần chúng nhất.

**Khoá SSH của GitHub chỉ chạy được một lệnh.** Dòng của nó trong `authorized_keys` mang
`restrict,command="…/deploy/deploy.sh"`: không shell, không chuyển cổng, sha đi vào qua
`SSH_ORIGINAL_COMMAND` và `deploy.sh` kiểm đúng 40 ký tự hex trước khi dùng. Lộ khoá này thì
người ta chỉ deploy lại được một bản đã có trên GHCR. GitHub giữ ba secret: `VPS_HOST`,
`VPS_SSH_KEY`, `VPS_KNOWN_HOSTS` — host key **ghim sẵn**, không `ssh-keyscan` lúc chạy, vì quét lúc
chạy là tin bất cứ máy nào đang trả lời địa chỉ ấy.

**VPS không giữ token nào dài hạn.** `ship` đưa `GITHUB_TOKEN` của chính lượt chạy vào stdin,
`deploy.sh` đăng nhập GHCR, kéo image, đăng xuất; token hết hạn khi job xong. Nhờ vậy image để
riêng tư cũng được.

**`deploy.sh` làm bảy việc, theo thứ tự:**

1. Đưa `~/cckiosk` (bản clone chỉ lấy `deploy/`) về đúng sha: cấu hình compose và traefik đi
   cùng code, không có lượt nào code mới chạy trên cấu hình cũ.
2. `kiosk-backup:local` không mang nhãn băm các file git theo dõi của `deploy/backup/` (trừ
   `restore-drill.sh`, thứ không vào image) thì build lại ngay trên
   VPS, và gắn nhãn mới. Image ấy không có trên registry, và bước sau chạy `--no-build`, nên
   thiếu bước này thì một `wal-push.sh` hay một dòng cron mới **không bao giờ lên máy**. So với
   nhãn trên image chứ không so với sha cũ: một lượt build hỏng giữa chừng rồi chạy lại vẫn thấy
   image còn cũ. `postgres` và `backup` cùng dùng image này, nên bước sau dựng lại cả hai.
3. Ghi `API_TAG=<sha>` vào `.env`, kéo image, `up -d --no-build`. Ghi vào `.env` để một lần
   `compose up` bằng tay hay một lần khởi động lại máy vẫn chạy đúng bản đã deploy.
4. Dựng lại bằng `--force-recreate` đúng service nào có file cấu hình đổi: `emqx` và `traefik`
   theo `deploy/emqx/`, `deploy/traefik/` so với sha cũ; `postgres` theo nội dung ba file mà
   chính container đang đọc so với bản checkout, nên một lượt dựng lại hỏng rồi chạy lại vẫn bắt
   được. Compose không nhìn nội dung file mount, và `git checkout` thay file bằng một inode mới,
   trong khi bind mount một file lẻ vẫn cầm inode cũ. Không có bước này thì service **chạy tiếp cấu
   hình cũ** và không có gì báo — với Traefik là router `api` trỏ vào một middleware chưa tồn
   tại, API ngoài internet trả 404 trong khi `/health` trong mạng compose vẫn 200. Dựng lại
   `postgres` làm cơ sở dữ liệu tắt vài giây; kiosk xếp hàng offline (§6.2.6). Lượt deploy không
   đụng các thư mục ấy thì không cắt gì.
5. Chờ `GET /health` qua mạng compose trả 200, tối đa 120 s. Bước 2–4 hỏng hoặc `/health` không
   đạt thì **lùi về sha ghi ở `.deployed`**, làm lại bước 2–4 theo sha ấy, và thoát lỗi: job đỏ,
   bản cũ vẫn phục vụ. Bước 2–4 chạy trong một subshell có `set -e`, gọi như một câu lệnh thường:
   bash bỏ qua `set -e` cho mọi thứ chạy trong một điều kiện, kể cả subshell, nên gọi nó trong
   `if` là để bước hỏng chạy tiếp các bước sau.
6. Đạt thì ghi sha mới vào `.deployed`.
7. Xoá image `api` cũ, giữ đúng hai bản: đang chạy và bản trước để lùi. Mỗi image ~1,1 GB trên
   ổ 17 GB.

Lượt deploy nào cũng chạy bằng `deploy.sh` **của sha cũ**: file ấy đã nạp vào shell trước khi
checkout thay nó. Một bước mới thêm vào `deploy.sh` vì vậy chỉ có hiệu lực từ lượt deploy
**sau** lượt mang nó lên, và lượt mang nó lên phải làm tay đúng bước ấy.

Container `api` chạy `prisma migrate deploy` trước khi nghe, nên lược đồ đi theo image. Lùi bản
an toàn là nhờ luật "nở rồi co" của §9.22.3: bản cũ vẫn chạy được trên lược đồ mới.

**`api` tin đúng số chặng proxy đứng trước nó.** Mọi request tới `api` production đều đi qua
Traefik, nên địa chỉ nguồn của socket luôn là container Traefik. `TRUST_PROXY_HOPS=1` cho Express
đọc IP thật từ `X-Forwarded-For` mà Traefik ghi; bật Cloudflare thì là 2 (§7.2). Throttler khoá
theo IP ấy. Dev không qua proxy nên để 0: tin một header mà không ai đứng giữa ghi thì ai cũng tự
khai IP được. Traefik bỏ `X-Forwarded-For` của mọi nguồn không nằm trong `trustedIPs`, nên một
người gọi thẳng không khai được IP giả qua hai chặng ấy.

**`GET /health` không cần đăng nhập**: `SELECT 1` lên Postgres và `PING` Redis, 200 khi cả hai
trả lời, 503 khi không. Nó **không** hỏi broker: EMQX chết thì kiosk mất đường lên nhưng HTTP vẫn
phục vụ được, và lùi bản không chữa được broker. Compose dùng nó làm `healthcheck` của `api`.

**Lần dựng đầu không nằm trong CD** vì nó sinh ra những thứ không bao giờ được vào git: tạo user
`deploy` và khoá SSH, `.env` với secret sinh ngay trên máy, chứng thư broker ký bằng CA đang nằm
trong firmware (khoá CA không rời máy người vận hành), user `svc-api` trong EMQX, và seed tài
khoản quản trị. Seed chạy từ tầng `build` của image, vì tầng chạy không có `tsx`.

Frontend không đi đường này: Vercel tự build mỗi lần push khi đã nối repo (E12-T7).

**Sao lưu: năm luật. Luật thứ tư chứng minh ba luật đầu, luật thứ năm báo khi chúng hỏng.**

1. **Hai loại bản sao, vì WAL chỉ phát lại được lên bản gốc vật lý.** `pg_dump` là bản xuất
   logic: dựng từ nó ra một cụm mới với LSN khác, nên WAL của cụm cũ **không áp được** lên đó.
   Có WAL mà thiếu bản gốc vật lý thì WAL chỉ là file chiếm đĩa. Mỗi đêm `backup.sh` viết ba
   file, và `postgres` đẩy WAL liên tục:

   | Chuỗi | File trong volume `backups` | Giữ | Dùng để |
   |---|---|---|---|
   | Logic chính | `<db>-<stamp>.dump.age`, mọi thứ trừ `FaceTemplate` | `BACKUP_KEEP_DAYS` (30) | dựng lại một đêm bất kỳ trong hạn; đọc lại một bảng |
   | Logic sinh trắc | `<db>-<stamp>.biometric.dump.age`, chỉ `FaceTemplate` | `BIOMETRIC_KEEP_DAYS` (7) | trả mẫu mặt cho bản logic chính |
   | Gốc vật lý | `<db>-<stamp>.base.tar.zst.age` — `pg_basebackup -Ft -X fetch`, tự đủ WAL để nhất quán | `BIOMETRIC_KEEP_DAYS` | điểm xuất phát để tua |
   | WAL | `wal/<segment>.zst.age` cùng `wal/<segment>.sha256` | `BIOMETRIC_KEEP_DAYS` | tua từ bản gốc tới một phút bất kỳ |

   `archive_timeout = 5min`, nên trong `BIOMETRIC_KEEP_DAYS` ngày gần nhất mất tối đa **5 phút**;
   cũ hơn thì mất tối đa **một ngày** (bản logic đêm). Gốc vật lý và WAL giữ theo hạn sinh trắc
   vì chúng chứa `FaceTemplate` (§9.22.7). `-X fetch` chép WAL viết trong lúc chụp ở **cuối**
   lượt chụp, nên `wal_keep_size = 256MB` giữ nó lại qua các checkpoint giữa chừng; thiếu nó thì
   một bản gốc dài hơn một chu kỳ checkpoint hỏng với "segment đã bị xoá". Segment bị ép đóng được postgres ghi số 0 phần còn
   trống, nên nhịp 5 phút không phình đĩa: đo 24/09, một segment 16 MB chỉ mang một lượt ghi
   nén `zstd` còn **~730 byte**, kể cả segment tái dùng sau checkpoint.
2. **Nén rồi mã hoá bằng khoá công khai, trước khi chạm đĩa.** Máy chạy sao lưu chỉ giữ **khoá
   công khai** của `age`; nó ghi được bản sao lưu nhưng **không đọc lại được bản cũ**. Ai chiếm
   được máy chủ vẫn không mở được lịch sử. Nén phải đi trước: bản đã mã hoá không nén được nữa.
   Một file chỉ mang tên thật khi đã ghi xong — ghi ra `.part`, dừng cả dây nếu **bất kỳ** khâu
   nào hỏng (`pipefail`), rồi mới đổi tên. Thiếu điều ấy thì `pg_dump` chết giữa chừng vẫn để
   lại một file mã hoá hợp lệ bọc một bản dump cụt, và script vẫn báo đã ghi.
3. **Một bản nằm ngoài máy.** Volume `backups` nằm trên chính ổ của VPS: nó cứu được xoá nhầm,
   không cứu được hỏng ổ, nhà cung cấp xoá máy, hay kẻ chiếm máy xoá sạch. Mỗi 5 phút
   `offsite.sh` trong container `backup` chép bằng `rclone` mọi file đã đổi tên xong mà chưa gửi
   sang một bucket S3 ngoài máy (Cloudflare R2, `OFFSITE_*`). File đã mã hoá từ trước khi chạm
   đĩa (luật 2), nên kho ngoài không cần là chỗ tin được. Bốn điều giữ nó đúng:
   - **Chỉ thêm, không ghi đè, không xoá.** `rclone copyto --ignore-existing`, rồi so md5 của
     object với file: tên đã có mà khác nội dung là lỗi và object ấy để nguyên. `--immutable`
     không làm được việc này: đo 24/09, `copyto --immutable` ghi đè một object khác nội dung mà
     vẫn trả 0. Bucket mang luật khoá (bucket lock) **5 ngày** cho mọi
     object, nên kẻ chiếm được VPS cùng token của nó vẫn không xoá được 5 ngày gần nhất. Token
     của VPS chỉ đọc-ghi object trên đúng bucket ấy; token của máy giữ khoá chỉ đọc.
   - **Bucket tự xoá theo hạn, theo prefix**, không phải VPS:

     | Prefix | File | Luật vòng đời xoá sau |
     |---|---|---|
     | `dump/` | logic chính | `BACKUP_KEEP_DAYS` (30) ngày |
     | `biometric/`, `base/`, `wal/` | ba chuỗi mang `FaceTemplate` | `BIOMETRIC_KEEP_DAYS − 1` (6) ngày |

     Ba chuỗi sinh trắc ngắn hơn một ngày vì R2 xoá object hết hạn có thể trễ tới một ngày, mà
     lời hứa của §9.22.7 tính tới lúc byte biến mất. Luật vòng đời khai trên bucket chứ không
     trong repo, nên đổi một trong hai biến là sửa luật bucket cùng lúc.
   - **Sổ gửi nằm cạnh file.** `backups/.offsite/sent` ghi tên từng file đã lên, nên mỗi lượt chỉ
     gửi file mới và không phải liệt kê bucket; tên nào hết hạn ở VPS thì rời sổ. Dấu `.sha256`
     của WAL không đi: chỉ `wal-push.sh` dùng nó.
   - **Dòng `offsite` của `ops.backup_run` chỉ được ghi khi lượt gửi hết mọi file còn nợ.** Một
     file gửi mãi không lên thì chuỗi `offsite` cũ dần và luật 5 báo.

   Thiếu `OFFSITE_BUCKET` thì `offsite.sh` không làm gì, và luật 5 báo chuỗi `offsite` cũ: thiếu
   bản ngoài máy là một lỗi cần người biết, không phải một tuỳ chọn.
4. **Kiểm phục hồi định kỳ, có số đo, cho cả hai loại.** `restore-drill.sh` dựng bản gốc mới
   nhất cộng mọi WAL sau nó vào một postgres vứt đi ở chế độ standby, chờ phát lại hết, báo
   **giao dịch cuối được phát lại lúc nào**; rồi dựng bản logic chính, **đếm dòng từng bảng** và
   **bấm giờ**. `restore-drill.sh --offsite` làm đúng hai lượt ấy nhưng kéo từ bucket bằng token
   chỉ đọc: đó là đường duy nhất còn lại khi VPS mất, nên nó cũng phải được diễn tập. Một bản sao
   lưu chưa từng phục hồi thử không phải bản sao lưu — nó là một file người ta tin là bản sao
   lưu, và khác biệt chỉ lộ ra đúng vào ngày tệ nhất.
5. **Hỏng thì phải có người biết trong 15 phút, không phải vào ngày cần phục hồi.** WAL đẩy hỏng
   là postgres giữ lại mọi segment tới khi đĩa đầy, và cả hệ dừng theo. `backup.sh` ghi một dòng
   vào `ops.backup_run` sau mỗi file đã đổi tên xong; dòng `wal` chỉ được ghi khi, trong 60 s,
   `pg_stat_archiver` báo một segment được đẩy sau lúc bản gốc bắt đầu **và** file của segment
   ấy có trong `wal/`. `pg_basebackup` luôn ép đóng một segment lúc kết thúc, nên đó là mỗi đêm
   một lần thử đầu-cuối đường WAL — và nó bắt được cả `archive_command = /bin/true`, thứ báo đẩy
   thành công mà không ghi gì. Cứ 15 phút `api` hỏi `pg_stat_archiver` và bảng ấy: lượt đẩy gần
   nhất hỏng, hoặc một chuỗi (`dump`, `biometric`, `base`, `wal`, `offsite`) quá
   `BACKUP_STALE_HOURS` (26) không có dòng mới, thì gửi mail cho
   mọi tài khoản ADMIN còn hoạt động, nhắc lại mỗi 24 giờ cho tới khi hết. Một người nhận hỏng
   không chặn người sau, và không làm cả lượt gửi lại. `BACKUP_STALE_HOURS = 0` tắt việc hỏi,
   cho máy dev không có container `backup`. Hỏng ở phía sao lưu không được kéo cơ sở dữ liệu
   chết theo: `pg-start.sh` không giao được `wal/` thì chỉ cảnh báo và để postgres chạy, để lỗi
   hiện ra thành đẩy WAL hỏng mà lượt hỏi bắt được.

**`wal-push.sh` giữ đúng hợp đồng của `archive_command`.** Trả 0 là nói với postgres "segment đã
an toàn, xoá được", nên chỉ trả 0 khi bản mã hoá và dấu `sha256` của bản gốc đã `sync` xuống đĩa
và đổi tên xong. Một segment đã đẩy mà postgres chết trước khi kịp ghi nhận thì sẽ quay lại: cùng
dấu là thành công, khác dấu là hai cụm đang ghi chung một kho, và phải từ chối. Từ chối mọi lần
đẩy lại thì một lần sập đúng lúc là đường WAL kẹt vĩnh viễn.

**Con số phải trả lời được, không phải lời hứa** (§9.22.2): mất tối đa bao nhiêu phút dữ liệu,
mất bao lâu để dựng lại, và lần kiểm phục hồi gần nhất là khi nào. Hai số đầu do thiết kế quyết,
số thứ ba do `restore-drill.sh` ghi ra.

**Vì sao EMQX chứ không phải mosquitto.** Tám topic của `contracts/mqtt_topics.yaml` chỉ đòi
QoS 1, retained và LWT — mosquitto làm đủ, và nó tốn ~5 MB RAM so với **382 MB** đo được của
EMQX. Chỗ quyết định nằm ở **§7.2**: device token là JWT xoay vòng khi còn 7 ngày, và ACL phải
chặn mỗi kiosk trong đúng `kiosk/{chính nó}/#`. Với mosquitto, cả hai thứ ấy sống trong file
`passwd` và `acl`, nên mỗi lần xoay token là backend phải ghi lại file rồi bắt broker nạp lại —
một đường điều khiển thứ hai nằm ngoài backend, trong khi backend mới là nguồn sự thật của
token. EMQX hỏi thẳng `api` qua HTTP để chấm vé, còn ACL là file theo username (§7.4), nên xoay token **không đụng tới
broker**. Đổi lại 382 MB RAM trên VPS và một cổng dashboard `18083` **bắt buộc không được ra
ngoài** — traefik chỉ cho nó qua sau xác thực, hoặc không map ra ngoài Docker network.

**Vì sao ghim đúng `6.3.1`.** Repo `emqx/emqx` không có tag trôi nổi cho dòng 5 — `emqx/emqx:5`
không tồn tại, dòng 5 chỉ phát hành bản đầy đủ kiểu `5.10.5`, nên ghim số đầy đủ là bắt buộc chứ
không phải lựa chọn. Cả hai dòng đều đóng gói **bản Enterprise kèm license `community`** (10 triệu
session, TPS vô hạn, hết hạn 2029-03-01), nên lùi về 5.x không đổi được điều khoản license, mà còn
tốn thêm RAM: 5.10.5 đo được **484 MB lúc nhàn rỗi** so với 382 MB của 6.3.1 sau khi đã chạy test.
Dòng 6 vừa mới hơn vừa nhẹ hơn.

**Trạng thái mặc định của image là mở, nên `emqx.conf` phải đóng nó lại.** Container vừa dựng
có `authentication = []` (cho nặc danh vào) và ACL mặc định `{allow, {security_profile, legacy}}`
(mở mọi topic trừ `$SYS/#`). Listener `8883` chạy được ngay bằng cert demo nằm sẵn trong image,
nhưng khoá riêng của cert đó công khai trong mọi bản EMQX nên nó **chỉ dùng được ở bàn thí
nghiệm**. Ba thứ ấy — authn hai tầng hỏi `api` (§7.4), ACL theo `kiosk/{chính nó}/#`, cert thật
— là nội dung của `emqx/emqx.conf` và `emqx/certs/`. Listener `ws:8083` và `wss:8084` mà image
bật sẵn bị `emqx.conf` tắt hẳn: không client nào nói MQTT qua websocket, và cổng không nghe thì
không phải canh.

**Retained phải ghi xuống đĩa, không để mặc định.** EMQX mặc định
`retainer.backend.storage_type = ram`, nên restart broker là mất sạch retained — đo được 0 bản
ghi còn lại sau `docker compose restart`. `contracts/mqtt_topics.yaml` hứa retained cho
`up/status` và `up/heartbeat`, và chỗ hứa ấy vỡ đúng vào ca tệ nhất: kiosk **đang bật** nối lại
rồi tự đăng `online` nên tự lành, còn kiosk **đang tắt** không đăng gì cả, nên `offline` do LWT
để lại biến mất và dashboard §4.7 không phân biệt nổi "đang tắt" với "chưa từng tồn tại" — một
kiosk hỏng cả tuần trông y như chưa bao giờ được lắp. `docker-compose.yml` vì thế đặt
`EMQX_RETAINER__BACKEND__STORAGE_TYPE=disc`, và đã đo lại: retained sống qua restart.

Firmware **không biết và không cần biết** đầu kia là broker nào: `net_mqtt` nói MQTT chuẩn qua
`esp-mqtt`, nên đổi broker là việc của `deploy/` và cert, không sửa một dòng firmware nào.

**Broker gọi bằng tên, không bao giờ bằng IP.** Một địa chỉ `192.168.x.x` chỉ định tuyến được
trong đúng một LAN, nên kiosk cắm IP vào `device/mqtt_uri` là kiosk chết ngay khi ai đó đổi
router — mà §7.6 vừa cho người vận hành đổi Wi-Fi ngay trên màn hình. Tên còn giữ cho **TLS**
đúng nghĩa: `esp-tls` đối chiếu host trong URI với SAN của chứng thư, và đó là thứ chặn kiosk
bị bẻ sang broker giả, nên tắt phép kiểm ấy cho tiện là bỏ luôn lớp bảo vệ.

**Ba thứ bất biến, mọi thứ còn lại thay được.** CA nằm trong ảnh firmware (`broker_ca.crt`, hạn
10 năm), **tên** broker, và `device/mqtt_uri`. Chứng thư máy chủ do chính CA ấy ký và sống
ngắn hơn nhiều; dời broker sang VPS khác, đổi IP, cấp lại sau khi hết hạn — tất cả chỉ là ký
lại một chứng thư và sửa một bản ghi DNS. **Không con kiosk nào phải nạp lại.** Điều ngược lại
mới đắt: sinh CA mới là phải nạp lại toàn bộ đội máy, nên `gen_certs.sh` **dùng lại CA sẵn có**
và chỉ tạo CA khi chưa có cái nào.

`gen_certs.sh` nhận danh sách tên và IP làm tham số, đưa hết vào SAN. Một chứng thư phủ cả tên
dùng sau này lẫn IP dùng ở bàn thí nghiệm thì không phải cấp lại lúc chuyển sang VPS — chỉ đổi
`mqtt_uri` sang tên, còn chứng thư đã khai sẵn tên ấy từ đầu. Khoá riêng của cả CA lẫn máy chủ
không rời `deploy/emqx/certs/`, và `.gitignore` chặn cả thư mục.

`.github/workflows/contracts.yml` là workflow quan trọng nhất: chạy lại generator từ `contracts/`, fail nếu code sinh ra khác code đã commit. Đây là thứ chặn 3 khối trôi khỏi nhau.

---

### 4.9 Cấm hardcode — mỗi hằng số có đúng một nguồn

Cùng một con số nằm ở hai chỗ thì sớm muộn hai chỗ sẽ lệch, và bên sai luôn là bên không ai
nhớ tới. Bảng dưới là nơi duy nhất được phép khai từng loại hằng số.

| Loại hằng số | Nguồn duy nhất | Cách phần còn lại lấy về |
|---|---|---|
| Chân GPIO | `firmware/components/bsp_board/include/app_config.h` + §2 | `#include "app_config.h"` |
| Kích thước, offset bản ghi trên flash | `sys_storage/include/storage_format.h` + §6.2 | include, có `static_assert`; riêng offset nhánh `recog` của header `MDLS` có bản thứ hai ở `models.service.ts` (§7.7), và trần một clip `STORAGE_SOUND_CAP_BYTES` có bản thứ hai ở `voices.service.ts` (§7.8) |
| Trường payload MQTT | `contracts/schema/*.json` | sinh code, §4.2 |
| Tên topic, QoS, retained | `contracts/mqtt_topics.yaml` | đọc file, không gõ chuỗi topic |
| File model đang deploy, sha256 | `contracts/models.lock.json` | đọc file |
| Đường dẫn dataset | `ml/configs/common/paths.yaml` | nạp config |
| Siêu tham số train, `input_hw` | `ml/configs/<nhánh>/*.yaml` | nạp config |
| Thang lượng tử hoá: bậc, cỡ bộ calib, bản vá ESP-PPQ của từng nhánh | `ml/configs/common/quant.yaml` | nạp config — đường TFLite lấy cùng `calib_samples` |
| URL, host, port, secret, chuỗi kết nối — backend và frontend | biến môi trường, khai ở `.env.example` | `config/env.schema.ts` · `lib/env.ts` |
| URL và credential trên kiosk | NVS `device/*` (§6.2.1), giá trị lùi khai ở `Kconfig` của component | đọc qua `sys_storage`, **không gõ vào `.c`** |
| Token bootstrap của lô firmware | `firmware/sdkconfig.secrets` — **gitignore**, người build tự đặt, giá trị trùng `DEVICE_BOOTSTRAP_TOKEN` của `api` (§7.3) | Makefile nối file vào `SDKCONFIG_DEFAULTS`, ra `CONFIG_NET_PROVISION_BOOTSTRAP_TOKEN`; `make fw-prod` **dừng** khi file vắng |
| Số hiệu firmware | `PROJECT_VER` trong `firmware/CMakeLists.txt` | `esp_app_get_description()->version`, **không gõ lại ở đâu** |
| Hạn vận hành: hạn liên kết đặt mật khẩu, hạn trả lời khiếu nại, tuổi tối đa của bản sao lưu mới nhất, tuổi tối đa của một lượt chấm công được tự tính (`PUNCH_REVIEW_AFTER_DAYS`, 7 ngày, §9.8), hạn của một lệnh gửi kiosk (`DEVICE_COMMAND_TTL_SECONDS`, 120 s, §4.6) | biến môi trường, khai ở `.env.example` | `config/env.schema.ts` — đây là thoả thuận nội bộ, đổi theo công ty chứ không theo luật, nên **không** nằm ở `PayrollPolicy` |
| Nhịp và ngưỡng của thông báo: giữ tin bao lâu, gom đẩy cho bàn bao lâu, giữ chỗ *tôi nhận việc này* bao lâu, kiosk mất kết nối bao lâu thì báo, bao nhiêu lượt giả mạo hay mặt lạ trong bao lâu thì thành một loạt, lượt đối soát chạy lúc nào | biến môi trường `NOTICE_KEEP_DAYS` (180 ngày), `NOTICE_PUSH_GATHER_SECONDS` (120), `NOTICE_CLAIM_HOURS` (24), `KIOSK_OFFLINE_ALERT_MINUTES` (60), `KIOSK_SPOOF_BURST` (5), `KIOSK_UNKNOWN_BURST` (20), `KIOSK_BURST_WINDOW_MINUTES` (10), `NOTICE_RECONCILE_CRON` (`0 * * * *`; rỗng là tắt, và rỗng là mặc định khi `NODE_ENV=test`, vì bộ e2e tự gọi lượt đối soát), khai ở `.env.example` | `config/env.schema.ts` — thoả thuận vận hành của từng công ty, cùng loại với hạn trả lời khiếu nại (§9.21.4) |
| Mốc nhắc, giờ gửi gom và khoảng yên của từng loại thông báo | `backend/src/modules/notifications/notice-kinds.ts` | import — cùng bảng tra nói ai nhận và khi nào việc đóng (§9.21.4), nên phía vẽ không giữ bản thứ hai của mốc nào |
| Phiên bản văn bản đồng ý sinh trắc đang phát | biến môi trường, khai ở `.env.example` | `config/env.schema.ts` — **máy chủ điền, client không gửi**: giá trị ghi vào `BiometricConsent` phải là bản mà chính máy chủ đang phát, nên để client gửi kèm là mở đường ghi một phiên bản không tồn tại |
| Tên khoá cache, TTL | `backend/src/common/cache/cache-keys.ts` | import |
| Tên hàng đợi, kiểu job | `backend/src/queue/queues.ts` | import |
| Ngưỡng của model: tin cậy phát hiện mặt, liveness, khớp mặt | `threshold_permille` trong khối của từng nhánh ở `ml/configs/common/quant.yaml`; số đo đứng sau nó ở `docs/measurements/<nhánh>/` | `quant-deploy` chép vào `meta.json` và `contracts/models.lock.json`, `pack` ghi vào header ảnh model (§6.2.2), kiosk đọc từ ngăn model đang chạy — không gõ lại ở đâu |
| Ngưỡng vận hành: chống trùng, cỡ mặt tối thiểu, phần mặt trong khung ngắm, sàn độ nét bề mặt, khoảng cách "có người", độ sáng, âm lượng, ngôn ngữ | NVS trên kiosk (§6.2.1), giá trị gieo ở `Kconfig` của component; `SET_CONFIG` từ trang một máy (§7.3) đổi được các khoá §6.2.1 nêu tên | đọc cấu hình lúc chạy |
| Giảm trừ gia cảnh, tỷ lệ BHXH/BHYT/BHTN, trần đóng | bảng `PayrollPolicy`, có `effectiveFrom` (§9.7) | đọc chính sách **hiệu lực tại ngày cuối kỳ**, không đọc "hiện tại" |
| Biểu thuế luỹ tiến từng phần | bảng `TaxBracket`, có `effectiveFrom` (§9.7) | như trên |
| Lương cơ bản, lương đóng bảo hiểm, phụ cấp | `CompensationRecord`, có `effectiveFrom` (§9.6) | **thêm dòng mới**, không sửa đè dòng cũ |
| Chuỗi hiển thị trên kiosk | `ui_kiosk/priv_include/strings.hpp` (`enum class StrId`) | `ui::text(StrId::X)`, **không gõ chuỗi vào `screens.cpp`** |
| Chuỗi hiển thị trên dashboard | `frontend/messages/{vi,en}.json` | `useTranslations()` của next-intl |
| Ngôn ngữ đang chọn | kiosk: NVS `ui/lang` (§6.2.1) · dashboard: đoạn locale đầu URL | `ui_kiosk_set_language()` · `params.locale` |

**Ba luật đi kèm:**

1. **`process.env` chỉ được đọc ở đúng một file mỗi khối** — `config/env.schema.ts` ở backend,
   `lib/env.ts` ở frontend. Nơi khác cần biến thì nhận qua tham số hoặc `ConfigService`. Đọc
   rải rác thì không ai biết ứng dụng thật sự cần những biến gì để chạy.
2. **Biến môi trường phải validate lúc boot, không phải lúc dùng.** Thiếu biến thì chết ngay
   lúc khởi động với thông báo rõ, thay vì `undefined` chui vào chuỗi kết nối rồi lỗi sau ba
   tiếng.
3. **`.env` không bao giờ commit; `.env.example` bắt buộc commit** và phải liệt kê **đủ mọi
   biến** với giá trị giả. Thêm một biến mà quên cập nhật `.env.example` là làm hỏng bước dựng
   môi trường của người tiếp theo.

Số đo được (latency, arena, accuracy) **không phải hằng số** — chúng nằm ở `docs/measurements/`
và ở `metrics.json` của từng run, không viết thẳng vào code.

---

## 5. Bảng task FreeRTOS + chia core + IPC

### 5.1 Nguyên tắc chia core

| Core | Giao cho | Vì sao |
|---|---|---|
| **Core 1 (APP_CPU)** | **CHỈ `ai_task`** | Một lượt model chiếm CPU liên tục **33 ms (detect), 73 ms (spoof), 246 ms (recog)** trên ESP-DL (`runtime_compare.md`). Để chung với `ui_task`/`cam_task` thì UI đứng hình cả phần tư giây mỗi lượt nhận diện, để chung Wi-Fi thì rớt gói. Độc chiếm 1 core là cách duy nhất giữ UI mượt trong lúc AI chạy |
| **Core 0 (PRO_CPU)** | Wi-Fi/lwIP (hệ thống) + camera + UI (`ui_kiosk`) + touch + audio + ToF + MQTT + sync | Toàn bộ là việc ngắn, phần lớn do DMA/ISR gánh; CPU chỉ điều phối |

**`ai_task` phải tự nuôi watchdog, và nhường một tick.** `CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU1` bật và timeout 5 giây, mà detect chạy **mỗi frame** nên core 1 bận liên tục và IDLE1 không bao giờ tới lượt. Đã thấy watchdog bắn thật khi chạy invoke liên tiếp trong `bench_ai`. Hai việc khác nhau, phải làm cả hai:

- `ai_task` **tự đăng ký** vào watchdog rồi `esp_task_wdt_reset()` sau mỗi step. Việc này bảo vệ chính nó: một model treo thì watchdog kêu tên `ai_task`. Một lần `Invoke()` lâu nhất là 1.074 ms, còn xa 5 giây, nên không cần hạ timeout.
- `ai_task` **nhường đúng một tick** sau mỗi frame. Ô của IDLE1 chỉ được nạp khi **chính IDLE1 chạy**; `esp_task_wdt_reset()` từ task khác không nạp hộ nó, nên không nhường là watchdog vẫn bắn tên IDLE1 dù `ai_task` báo cáo đều. Một tick 1 ms trên mỗi 210 ms của detect là 0,5% core 1 — rẻ hơn nhiều so với bỏ IDLE1 ra khỏi watchdog, việc **không được** làm.

**Core 1 bão hoà, đừng trông vào chỗ trống của nó.** Camera ra một frame mỗi 70,5 ms còn detect tốn 209 ms, nên AI xử lý được 1 trong 3 frame và không có lúc nào rảnh. Ý định cũ "chuyển `mqtt_task` + `sync_task` sang core 1 vì chúng chỉ chạy khi AI nghỉ" vì thế không dùng được: AI không nghỉ. Core 0 quá tải thì phải giảm việc của core 0 hoặc giảm tần suất chạy detect, không phải đẩy sang core 1.

**Preview chạy song song lấy mất 16,6% của AI.** Core 0 đẩy frame camera và overlay của `ui_kiosk` qua PSRAM (~8,7 MB/s), core 1 quét `arena_big` cũng qua PSRAM. Đo với tải đúng bằng lưu lượng đó: một khuôn mặt đi từ 1.758 ms lên **2.050 ms**, và cả ba nhánh chậm đều nhau 16,0–16,7%. **Kể cả detect, dù arena của nó nằm ở SRAM nội** — trọng số vẫn đọc từ flash qua mmap, mà flash và PSRAM dùng chung MSPI lẫn cache dữ liệu. Nên đặt arena ở SRAM **không** miễn nhiễm với tranh chấp bus; muốn giảm khoản 16,6% này thì phải giảm lưu lượng của core 0, không phải chuyển arena.

### 5.2 Bảng task

| Task | Component | Core | Prio | Stack | Kích hoạt | Nhiệm vụ |
|---|---|---|---|---|---|---|
| `cam_task` | `drv_camera` | 0 | 7 | 4 KB | mỗi frame (~15 fps); màn phủ kín: thêm mỗi lần overlay đổi | `esp_camera_fb_get()` → vẽ preview kèm overlay của `ui_kiosk` → đẩy con trỏ vào `q_frame_ai` (overwrite). Màn phủ kín: chờ overlay mới tối đa một chu kỳ khung trước khi lấy khung (§4.5.5h) |
| `tof_task` | `drv_tof` | 0 | 6 | 3 KB | ngắt GPIO3 / poll 100 ms | Đọc khoảng cách → phát `EVT_PRESENCE_ON/OFF`, đánh thức hệ thống |
| `audio_task` | `drv_audio` | 0 | 6 | 4 KB | chờ `q_audio` | Nạp `snd/ok.wav` và các câu của ngôn ngữ đang chọn từ partition `assets` vào một vùng PSRAM cấp **một lần lúc lên**, rồi phát theo `app_sound_t`: giữ mẫu xong không phải đọc file. Lượt mở cửa của người có clip tên thì đọc clip ấy từ LittleFS và ghép "Xin chào" với tên trong vùng câu nói (§7.8). Đổi ngôn ngữ thì nạp lại vào chính vùng ấy trước lần phát kế (§6.2.8). Không có clip phát được, hay phát hỏng, thì báo `AUDIO_FAULT` |
| `touch_task` | `drv_touch` | 0 | 5 | 3 KB | ngắt INT GPIO14; poll 20 ms chỉ khi đang có ngón tay, bằng nhịp `ui_task`, để thanh trượt nhận đủ từng điểm (§4.5.5h) | Đọc GT911 → ô `s_touch` của `ui_kiosk` (§5.3). Không ai chạm thì không có giao dịch I2C nào ngoài một lượt đọc an toàn mỗi giây, phòng ngắt lỡ |
| **`ai_task`** | `svc_vision` | **1** | 5 | 8 KB | chờ `q_frame_ai` | mỗi khung một `svc_vision_step()`: detect, và khi mặt đã ổn định thì spoof → recog → tra bảng ngay trong bước đó (§4.5.5d); kết quả khác `NONE` → `q_result`; `esp_task_wdt_reset()` sau mỗi step (§5.1). Máy nghỉ, màn Cập nhật hay một màn phủ kín đang mở thì model nghỉ, khung trả thẳng về pool (§5.4) |
| `ui_task` | `ui_kiosk` | 0 | 4 | 4 KB | tick 20 ms | Chạy `ScreenManager`, dựng ảnh overlay cho `cam_task`, đọc điểm chạm ở `s_touch`, đọc `eg_system`, đẩy `q_audio` mỗi khi giữ được một mẫu ghi danh mà không chờ. **Không cầm panel**: `cam_task` vẽ mọi màn, kể cả màn phủ kín (§4.5.5h) |
| `attend_task` | `svc_attendance` | 0 | 4 | 4 KB | chờ `q_result` | State machine, chống trùng, ghi LittleFS, mở cửa, đẩy `q_audio` + `q_uplink` |
| `mqtt_task` | `net_mqtt` | 0 | 3 | 6 KB **ở PSRAM** | esp-mqtt tự tạo | pub/sub, TLS |
| `ota_task` | `net_ota`, `net_provision`, `svc_voice` | 0 | 3 | 8 KB | lệnh `down/ota`; bit `NEED_TICKET`; bit `BROKER_REFUSED`; bit `RENEW_TICKET`; bit `SYNC_VOICES`; mốc đổi vé | **Giữ phiên HTTPS duy nhất của máy**: tải firmware / models, verify sha256, ghi partition; xin vé khi chưa có, đổi vé khi sắp hết hạn, và hỏi lại vé khi broker từ chối (§7.3); đồng bộ clip tên khi bit `SYNC_VOICES` lên hay tới mốc giờ (§7.8). Cắt broker trước mỗi phiên tải firmware hay models |
| `sync_task` | `svc_sync` | 0 | 2 | 5 KB | 5 s hoặc khi `q_uplink` có dữ liệu | Đẩy bản ghi offline lên MQTT, chờ ack, đẩy con trỏ; **phát `up/heartbeat` mỗi `GEN_TOPIC_HEARTBEAT_INTERVAL_S`**; áp lệnh của `q_cmd` và `q_roster`, phát sự kiện của `q_event` |
| `net_task` | `net_wifi` | 0 | 3 | 4 KB | một nhịp lúc boot | Chờ link rồi giương `WIFI_OK`, để `app_main` không bị giữ chỉ để biết là không có sóng. Chờ **tới khi có**, không bỏ cuộc sau 30 s: máy mới lắp nhận Wi-Fi từ người lắp gõ trên màn, thường sau lúc boot rất lâu, và bỏ cuộc thì nó không đăng ký cho tới lần khởi động sau. Có vé thì nối broker, chưa có thì giương `NEED_TICKET` cho `ota_task`; rồi mở SNTP. Xong thì tự xoá |
| `console` | `main/app_console` | tự do | 2 | 8 KB | lúc boot, khi `CONFIG_APP_CONSOLE` bật | REPL trên USB: `nvs get/set/del` (§6.2.1) và `heap`. Có ở `dev` và `bench`, kể cả bản `fleet` dựng từ `bench`; `prod` tắt |
| `cam_task` của driver | esp32-camera | 0 | 23 | 4 KB | ngắt DMA camera | Driver tự tạo: ghép dữ liệu DMA thành khung trong pool, đẩy khung đầy vào hàng đợi mà `esp_camera_fb_get()` chờ. Trùng tên với hàm `cam_task` của `app_tasks.c`, nhưng task của dự án tên là `cam` |
| `wifi` | IDF | 0 | 23 | 6,5 KB | — | Driver Wi-Fi |
| `tcpip` | lwIP | tự do | 18 | 3 KB | — | Ngăn xếp TCP/IP; SNTP chạy trong đây |
| `esp_timer` | IDF | 0 | 22 | 3,5 KB | — | Callback hẹn giờ: tự đóng cửa (§4.5.5e), thử nối lại Wi-Fi |
| `sys_evt` | IDF | — | 20 | 2,25 KB | — | Vòng sự kiện mặc định: sự kiện Wi-Fi và IP |
| `ipc0` / `ipc1` | IDF | 0 / 1 | 24 | 1,25 KB mỗi cái | — | Chạy một hàm trên lõi kia, vd. đỗ lõi còn lại lúc ghi flash |
| `IDLE0` / `IDLE1`, `Tmr Svc` | FreeRTOS | 0 / 1, — | 0, 1 | 1,5 KB mỗi cái, 2 KB | — | Idle dọn task đã xoá và bị watchdog canh; timer FreeRTOS thì dự án không dùng |
| `main` | IDF | 0 | 1 | 3,5 KB | lúc boot | Chạy `app_boot`, khởi các task rồi return; IDF xoá nó và trả stack |

**Ngăn xếp `mqtt_task` nằm ở PSRAM.** `CONFIG_MQTT_TASK_STACK_ON_EXTERNAL_MEMORY` đẩy 6 KB ấy
ra bộ nhớ ngoài; khối điều khiển task vẫn ở RAM nội. Không phải chọn cho nhanh mà là chọn cho
chạy được: heap nội đo trên `dev` còn **1.848 B trong vùng chính 225 KB**, và mảnh liền lớn nhất
của cả hệ là 5.620 B — esp-mqtt xin 6.144 B nên nó không khởi động nổi. Đây không phải phân
mảnh: vùng giữ mảnh ấy có **đúng một** khối trống. RAM nội đơn giản là đã hết, mà 92 KB trong đó
là hai bộ đệm DMA của màn hình và camera, thứ **bắt buộc** phải ở RAM nội.

Luật kèm theo của IDF là ngăn xếp ở PSRAM không được chạm khi cache flash tắt. Điều kiện ấy
thoả về mặt cấu trúc: `spi_flash_disable_interrupts_caches_and_other_cpu()` đỗ hẳn lõi kia và
tắt ngắt suốt lượt ghi flash, nên không task nào chạy được lúc đó. Cùng chính sách với
`MBEDTLS_EXTERNAL_MEM_ALLOC` và hai arena TFLM: **RAM nội để dành cho DMA**.

`ota_task` 8 KB **thường trú từ lúc boot** ở mọi profile, và chỗ cho nó có được nhờ hạ đệm bounce
LCD xuống 20 dòng (§6.4), không phải nhờ đẩy thêm ngăn xếp sang PSRAM: đủ mười task chạy, đáy RAM
nội đo 23/09 còn 38.067 B (`ram.md` §10.1). Ngăn xếp xin sau cùng giờ là console 8 KB, nên nó là
thứ hụt đầu tiên: bản `fleet` ngày 10/10 log `app_console: repl: ESP_FAIL` khi khối liền lớn nhất
chỉ còn 4,3 KB (`ram.md` §12).

**Xin vé đi chung `ota_task`, không dựng task riêng.** Hai việc cần đúng một thứ: một phiên
HTTPS tin bộ CA công khai, chạy trên ngăn xếp RAM nội vì cuối việc là ghi flash (NVS hoặc
partition), với broker đã cắt. Một task thứ hai là thêm 8 KB RAM nội mà `dev` vốn không còn. Hai
việc cũng không bao giờ trùng nhau: lệnh `down/ota` chỉ tới qua broker, mà lúc còn xin vé thì
broker chưa nối. Cái giá là tên task hẹp hơn việc nó làm.

**`ui_task` lấy 4 KB chứ không 8 KB.** `ram.md` §3.1 đo trên `bench` thấy nó còn trống 6.772 B
trên 8.192 B cấp, tức cả vòng đời chỉ chạm **1.420 B**; 4.096 B để lại biên 2.676 B. Bốn KB thu
về đi thẳng cho ngăn xếp mà esp-mqtt tự xin lúc `mqtt_task` lên, thứ mà bản `dev` không còn chỗ
liền mạch để cấp (§6.4). `ai_task` **không** cắt được dù cùng cấp 8 KB: nó chỉ còn 1.284 B trống,
và đó là lúc mới chạy detect — spoof với recog đi sâu hơn.

> **Quy tắc priority**: mọi task ứng dụng phải < 18 để không chèn Wi-Fi stack. Task có deadline cứng (cam, tof, audio) đặt cao hơn task chỉ cần "mượt mắt" (ui) và task nền (sync).

### 5.3 Bảng Queue / Mutex / Semaphore / EventGroup

| Đối tượng | Kiểu | Kích thước | Gửi | Nhận | Vì sao đặt ở đây |
|---|---|---|---|---|---|
| `q_frame_ai` | Queue, **depth 1**, `camera_fb_t*` | 1 × 4 B | `cam_task` | `ai_task` | Depth 1, **luôn xử lý frame mới nhất** → không dồn RAM, không trễ tích luỹ. Người gửi **nhận trước rồi mới gửi**, không dùng `xQueueOverwrite`: khung bị đẩy ra phải được trả về pool bằng tay, mà `xQueueOverwrite` vứt con trỏ đi lặng lẽ và pool rỉ máu sau vài giây |

**Không có hàng đợi preview, và đó là một quyết định đo được.** Ý cũ — `cam_task` đẩy khung
sang `ui_task` để `ui_task` vẽ — thêm **một task nữa giữ khung**, mà `fb_count` = 4 hiện chỉ vừa
đủ cho `ai_task` giữ một và `cam_task` giữ một: thiếu một ô để lấp là chu kỳ thành *lấp + xử lý*
thay vì `max(lấp, xử lý)`, đúng cơ chế đã kéo preview **14,18 → 8,1 fps** (§6.3, `latency.md` §6).
Nên khung **không đi đâu cả**: `cam_task` vẽ ngay tại chỗ nó đang cầm khung, và `ui_kiosk` chỉ
đưa xuống một **ảnh overlay** để đè lên từng dải 20 dòng đúng lúc dải ấy đang được gom (§4.5.5h).
Overlay vì thế không tốn thêm một byte nào trên SPI và không tốn thêm một lượt quét PSRAM nào.
`ui_task` không cầm panel ở màn nào; màn phủ kín cũng do `cam_task` vẽ, ngay khi overlay đổi (§4.5.5h).

**Không có semaphore giữa ISR camera và `cam_task`.** `esp_camera_fb_get()` đã tự chặn cho tới khi có khung, nên một binary semaphore nữa chỉ là tầng chờ thứ hai chờ đúng thứ mà tầng dưới đã chờ. Tầng dưới ấy là của esp32-camera: ngắt DMA báo cho `cam_task` riêng của driver (§5.2) qua một hàng sự kiện, và khung đầy nằm trong hàng 3 con trỏ — `GRAB_LATEST` với pool 4 khung — chờ `esp_camera_fb_get()` lấy.

| `q_result` | Queue, depth 4, `svc_vision_result_t` | 4 × 156 B | `ai_task` | `attend_task` | Tách hẳn tính toán khỏi nghiệp vụ |
| `s_touch` | **`std::atomic<int32_t>`** trong `ui_kiosk`, không phải queue | 4 B | `touch_task` | `ui_task` | Điểm chạm là **mức, không phải chuỗi sự kiện**: `ui_task` chỉ cần biết ngón tay *đang* ở đâu tại mỗi nhịp 20 ms. Hàng đợi ở đây phát lại những điểm đã cũ và làm nút bấm trễ theo độ sâu hàng đợi. Một người ghi, một người đọc, `release`/`acquire` — không khoá, không cũ. Ngón nhấc lên lưu `-1` và `ui_task` dựng lại cú thả: tại chỗ ngón đặt xuống nếu ngón chưa trượt quá `kTapSlopPx`, còn trượt xa hơn là kéo, chỉ thanh trượt nhận (§4.5.5h). **Mỗi lần đặt ngón mang một số thứ tự 7 bit** cùng toạ độ (y 12 bit, x 12 bit, số thứ tự ở bit 24–30): ngón nhấc rồi một ngón khác đặt xuống trong cùng một nhịp thì ô chỉ còn điểm mới, và số khác đi là cách duy nhất `ui_task` biết lần bấm cũ đã xong. Thấy số mới khi lần cũ còn mở, nó dựng cú thả cho lần cũ rồi mới nhận lần mới. Thiếu số ấy thì hai cú bấm nối nhau đọc thành một cú trượt dài: đo 01/12 trên kiosk, 2 trong 67 lần bấm nhanh có lần nhấc và lần đặt cách nhau 3 ms, cú trước không kích hoạt và cú sau, một lần kéo thanh độ sáng, bị bỏ cả. Có số thứ tự, đo lại: 77 trên 77 lần bấm tới màn, 7 lần trong đó được tách ra nhờ số |
| `s_offer` (+ `s_offer_lock`) | **`portMUX_TYPE` + một `ui_kiosk_verdict_t`** trong `ui_kiosk`, không phải queue | 44 B | `attend_task` | `ui_task` | Phán quyết cũng là **mức**: màn chỉ cần câu mới nhất, và mỗi nhịp 20 ms so số thứ tự để biết có câu mới. Nhưng nó dài hơn một từ máy (loại, track, mã, tên), nên một atomic không chở hết, còn chép rời thì tên của người này đi với mã của người kia. Chép dưới spinlock: vài chục byte, không gọi gì bên trong |
| `q_audio` | Queue, depth 4, `app_sound_request_t` | 4 × 8 B | `attend_task`, `ui_task` | `audio_task` | Phát âm không được chặn nghiệp vụ; chỉ lượt mở cửa và mẫu ghi danh giữ được mới lên tiếng (§6.2.8). Lượt mở cửa mang mã người để máy đọc tên (§7.8), 0 khi không có |
| `q_uplink` | Queue, depth 16, `storage_attend_record_t` | 16 × 48 B | `attend_task` | `sync_task` | **Chỉ là lời nhắc, không phải hàng đợi thật**: bản ghi đã nằm trên LittleFS kèm con trỏ trước khi chạm vào đây (§6.2.6), nên đầy là chuyện bình thường chứ không phải lỗi — nhất là khi `sync_task` chưa tồn tại. Vì vậy chỉ log **một lần** ở cạnh đầy, không log mỗi bản ghi |
| `q_cmd` | Queue, depth 4, `device_command_t` | 4 × 160 B | task của esp-mqtt | `sync_task` | `on_broker_message` chạy trên task của esp-mqtt và header của `net_mqtt` cấm chặn lâu ở đó, mà `OPEN_DOOR` giữ cửa 3 s còn `REBOOT` thì không trả về. Nên callback chỉ **phân tích** payload rồi bỏ vào đây. Đầy thì **rơi lệnh và ghi log**: chờ ở đó là chặn cả đường MQTT, kể cả `attendance` đang lên |
| `q_roster` | Queue, **depth 1072**, lệnh roster 576 B, bộ đệm ở PSRAM | 1072 × 576 B = 603 KB PSRAM | task của esp-mqtt (chờ 3 s); `ui_task` báo mẫu vừa chụp (200 ms); `ota_task` xoá bảng khi vé chết (2 s) | `sync_task` | Sâu bằng một lượt đồng bộ lại trọn vẹn: 1.000 mẫu (`CONFIG_FACEDB_MAX_RECORDS`) cộng 64 `ASSIGN` cộng 8 chỗ dư. Rơi một lệnh ở đây là một khe hở (§9.23), nên đầy thì bên gửi **chờ, có hạn 3 s** — dài hơn một lần ghi bảng mặt (1,8–2,3 s), ngắn hơn 5 s chờ PUBACK của `sync_task`, vì lúc chờ task của esp-mqtt không xử lý được PUBACK nào |
| `q_event` | Queue, depth 8, `app_event_t` | 8 × 88 B | `ai_task`, `tof_task`, `attend_task`, `audio_task`, `sync_task`, `ota_task`, `ui_task` | `sync_task` | Người phát sự kiện **không được publish**: `net_mqtt_publish` ở QoS 1 chờ PUBACK, mà `ai_task` đứng lại chờ mạng là mất khung. Item là bản rút gọn 88 B chứ không phải `device_event_t` 336 B — người phát biết **lỗi gì**, `sync_task` mới biết `deviceId` với giờ |
| `q_ota` | Queue, depth 1, `ota_manifest_t` | 1 × 1.856 B | task của esp-mqtt | `ota_task` | Cùng lý do `q_cmd`: callback chỉ phân tích rồi bỏ vào đây, vì tải một ảnh firmware mất hàng chục giây và chặn ở đó là chặn cả đường MQTT. **Sâu đúng 1**: hai bản kê khai cùng lúc thì bản thứ hai là thừa — máy chỉ cài được một ảnh, và bản mới hơn sẽ được phát lại. Đầy thì rơi và ghi log |
| `q_presence` | Queue, depth 2, `app_presence_t` | 2 × 4 B | `tof_task` | `attend_task` | Máy trạng thái cần **cạnh**, không cần khoảng cách. Depth 2 đủ cho một lần vào và một lần ra chưa kịp xử lý. Cạnh rơi thì **phải log**: mất một `PresenceOff` là máy nằm lại ở `Detecting` cho tới khi có phán quyết thị giác, và im lặng thì không ai lần ra được |
| **`m_i2c`** | Mutex | — | GT911, VL53L1X, PCF8574, DS3231 | — | **Bắt buộc** — 4 thiết bị 1 bus, 3 task khác nhau truy cập |
| **`m_facedb`** | Mutex | — | `ai_task` (tra bảng, chờ 200 ms); người ghi lấy nó ngắn lúc sửa và lúc nén bảng | — | Bảng embedding bị sửa giữa lúc đang so khớp = kết quả sai |
| **`m_facedb_io`** | Mutex | — | mọi đường ghi bảng: `sync_task` (roster, đánh dấu mẫu đã báo) và `ui_task` chờ tới 4 s; `ai_task` (giữ mẫu đăng ký) chờ 200 ms | — | Ghi 576 KB xuống LittleFS mất 1,8–2,3 s, mà `m_facedb` chỉ chờ 200 ms: giữ `m_facedb` suốt phép ghi thì `lookup` hết giờ và người thật bị từ chối. Khoá này xếp hàng **người ghi với người ghi**, để phép ghi dài chạy ngoài `m_facedb` mà ảnh bảng vẫn không bị sửa giữa chừng |
| **`m_littlefs`** | Mutex, chờ 5 s | — | mọi task gọi `sys_storage`, cho cả LittleFS lẫn NVS | — | LittleFS không thread-safe mặc định |
| `s_send_lock` | Mutex, nội bộ `net_mqtt` | — | người publish | — | Mỗi lúc một lượt publish QoS 1 cộng chờ PUBACK |
| `s_acked` | Binary semaphore, nội bộ `net_mqtt` | — | handler sự kiện của esp-mqtt | người publish | PUBACK đã về. Báo hiệu giữa hai task, không làm khoá |
| `m_door` | Mutex | — | `attend_task`, `sync_task` (lệnh `OPEN_DOOR`), task của `esp_timer` | — | `open()` và callback tự đóng cùng đụng trạng thái tay servo (§4.5.5e). Khoá lá: không lấy khoá nào khác bên trong |
| `s_bounce_free` | Counting semaphore, **2 suất** | — | callback `esp_lcd` | `drv_lcd` | Đệm bounce được trả lại thì mới nạp lượt sau. Có hai đệm nên phải đếm được hai suất: binary chỉ giữ được một, đệm rỗi thứ hai sẽ nằm không. Callback **trả** cờ yield cho `esp_lcd` tự nhường, không tự gọi `portYIELD_FROM_ISR` |
| `s_ready` (nội bộ `drv_tof`) | Binary semaphore | — | ISR GPIO3 | `tof_task` | Một lần đo xong là một lần đánh thức, không có suất để dồn |
| `s_report` | Binary semaphore, nội bộ `drv_touch` | — | ISR GPIO14 | `touch_task` | GT911 có điểm chạm; cùng lý do `s_tof_int` |
| `s_published` | Binary semaphore, nội bộ `ui_kiosk` | — | `ui_task` | `cam_task` | Màn phủ kín: `cam_task` chờ overlay mới tối đa một chu kỳ khung rồi mới vẽ (§5.2) |
| `eg_system` | EventGroup | 4 B | mọi task | `ui_task`, `sync_task`, `ota_task` | Bit: `WIFI_OK` `MQTT_OK` `TIME_OK` `DB_LOADED` `AI_READY` `OTA_RUNNING` `PRESENT` `NEED_TICKET` `BROKER_REFUSED` `RENEW_TICKET`. Thay cho 10 biến cờ rời rạc. `BROKER_REFUSED` do callback của esp-mqtt giương khi CONNACK từ chối, `ota_task` hạ khi đã hỏi `api` xong. `RENEW_TICKET` do lệnh `ROTATE_TOKEN` giương, `ota_task` hạ khi đã có vé mới |
| `s_state` | EventGroup, nội bộ `net_wifi` | 4 B | handler sự kiện Wi-Fi | `net_wifi_wait_connected()` | `net_wifi` ở L3 không được phụ thuộc lên `app_wiring` ở L7 (§4.5.4), nên trạng thái link phải có chỗ đứng ngay trong component. `net_task` là nơi duy nhất bắc bit này sang `WIFI_OK` của `eg_system` |

**Đường của `EVT_PRESENCE_ON/OFF`.** `drv_tof` chỉ trả khoảng cách (§2.3D), nên `tof_task` là
chỗ biến khoảng cách thành hai cạnh: dưới `vision.present_mm` là có người, trên ngưỡng đó cộng
một dải trễ là hết người, và **chỉ cạnh** mới đi vào `q_presence`. Trạng thái thì đi ra bằng
bit `PRESENT` của `eg_system`, vì `ui_task` chỉ cần biết có ai đứng đó không trên mỗi nhịp
20 ms chứ không phải chờ cạnh. Một người ghi là `tof_task`, hai người đọc hai kiểu khác nhau —
hàng đợi cho `attend_task`, bit cho `ui_task` — nên không cần fan-out. E7-T7 không cần gì
trong số này: `drv_tof` chỉ trả khoảng cách và giương `s_tof_int`.

**Handle của queue và event group nằm ở `main/app_wiring.c`.** `common/include/app_events.h`
(L0) khai `app_presence_t`, `app_sound_t` và bảng bit của `eg_system` — những thứ khai được mà
không cần biết tầng nào tồn tại. Bản thân handle thì không: `q_uplink` chở
`storage_attend_record_t` của L2 và `q_result` chở `svc_vision_result_t` của L4, nên chỗ duy
nhất thấy đủ để dựng chúng là tầng nối dây ở L7 (§4.5.4 luật 2).

**Quy tắc ISR (bắt buộc)**
- ISR **chỉ** gọi `xQueueSendFromISR` / `xSemaphoreGiveFromISR` + `portYIELD_FROM_ISR()`. Không log, không I2C, không malloc.
- ISR gắn `ESP_INTR_FLAG_IRAM` và hàm phải `IRAM_ATTR` nếu bật flash-suspend hoặc OTA đang ghi flash. Ngắt do driver IDF giữ cũng theo luật ấy qua Kconfig của chính driver: `CONFIG_I2S_ISR_IRAM_SAFE` bật ở `sdkconfig.defaults.esp32s3`, vì máy ghi flash ngay trong lúc phát tiếng — con trỏ đường lên sau PUBACK, NVS, bảng mặt — mà một lần ghi giữ cache tắt quá một buffer 15 ms là vòng DMA không được xoá, phát lại tiếng cũ.
- Mutex **không dùng được** trong ISR — cần khoá thì dùng `portMUX_TYPE` + `portENTER_CRITICAL_ISR`.

**Quy tắc chống deadlock**
Thứ tự lấy khoá cố định trên toàn dự án: `m_facedb_io` → `m_facedb` → `m_littlefs` → `m_i2c`. Không bao giờ lấy ngược. Panel SPI không có khoá nào: chỉ `cam_task` ghi panel, kể cả màn tiến trình OTA (§4.5.5h). Mọi `xSemaphoreTake` đều có timeout, không dùng `portMAX_DELAY` cho mutex.

**Vùng khoá của `m_facedb` phải ngắn hơn hạn chờ của chính nó.** `lookup` chờ 200 ms, nên mọi
đường giữ `m_facedb` lâu hơn thế đều là lỗi, kể cả khi thứ tự khoá đúng. Phép ghi bảng xuống
flash là đường duy nhất như vậy, và nó ra ngoài bằng `m_facedb_io`: lấy `m_facedb_io`, lấy
`m_facedb` đúng lúc nén và đóng dấu header rồi thả ngay, ghi flash dưới một mình `m_facedb_io`.
Người ghi khác chờ ở cửa `m_facedb_io` tới 4 s; `ai_task` thì không đứng sau phép ghi nào. Lượt tra bảng không qua cửa ấy, còn lúc giữ một mẫu đăng ký nó chỉ chờ 200 ms như lượt tra bảng: quá hạn thì mẫu ấy chưa được giữ, và khung xác thực kế tiếp thử lại (§4.5.5d). Chờ lâu hơn là đứng nguyên một bước trong lúc watchdog 5 s đang đếm.

### 5.4 Các mức nghỉ và đường đánh thức

Ý đồ này rải ở ba mục: §2.3D chọn GPIO3 cho ngắt VL53L1X **vì nó là RTC GPIO, dùng
được làm nguồn đánh thức**; §2.6 bỏ luôn chân SQW của DS3231 với lý do "đánh thức đã có ngắt
VL53L1X"; §3 lớp 5 đòi "ToF không thấy người → không chạy model nào, tiết kiệm ~70%". Mục này
đặc tả **máy nghỉ thế nào**.

**Vì sao đáng làm.** Bảng §2.5 lúc rảnh, chưa tính loa và servo: ESP32-S3 ~100 mA, OV5640 đang
stream **120 mA**, LCD cộng đèn nền ~100 mA, VL53L1X 20 mA, GT911 5 mA — tổng ~345 mA. Tắt mỗi
đèn nền là cắt được chưa tới một phần ba. Hai khoản còn lại, **camera và CPU**, mới là phần
§3 lớp 5 nhắm tới.

**Một mốc thời gian, một ngưỡng, hai mức.** Mốc là `esp_timer_get_time()` — đơn điệu, vì SNTP
chỉnh đồng hồ tường và một đồng hồ bị chỉnh từng làm màn nháy. Mọi nguồn đánh thức chỉ làm đúng
một việc: ghi lại mốc ấy.

| Mức | Điều kiện | Tắt gì | Cắt được (§2.5, 🔬 chưa đo trên board này) |
|---|---|---|---|
| **Thức** | vừa có nguồn đánh thức, hoặc màn phủ kín đang mở, hoặc đang lấy mẫu đăng ký | — | 0 |
| **Nghỉ** | **60 s** không nguồn nào | `ai_task` bỏ `svc_vision_step`, xoá hộp mặt trên kính và báo `NO_FACE` một lần; thêm: đèn nền tắt, **ST7796 vào `SLPIN`**, **OV5640 vào standby mềm**, `cam_task` thôi lấy khung, `touch_task` chỉ còn chờ ngắt INT, `ui_task` giãn 20 → 200 ms, `attend_task` thôi dựng trang cài đặt | ~100 mA đèn + ~120 mA camera + phần bộ điều khiển panel và số lần đánh thức CPU |

**Đúng hai mức, không ba.** Cho model nghỉ sớm ở 4 giây rồi mới tắt màn ở phút thứ nhất thì
khoảng giữa ấy là một vùng chết: màn sáng, preview chạy, người dùng thấy một cái máy đang
sống, mà **không model nào nhìn khung hình**. Tệ hơn, model đã ngủ thì nó không thấy được mặt
nữa, nên nguồn "mặt giữ thức" mất tác dụng và việc chấm công quay về phụ thuộc mỗi ToF — đúng
cái §4.5.5f cấm. Đổi lại chỉ được **CPU của core 1**, khoản nhỏ nhất trong ba, trong khi camera
120 mA và đèn nền 100 mA vẫn bật suốt vùng chết ấy. Không đáng, nên: **màn sáng thì máy làm
việc đầy đủ, màn tắt thì mọi thứ nghỉ cùng lúc.**

Ngưỡng nghỉ là **một phút** chứ không phải hai chục giây: người đứng đọc màn hình, quay đi lấy thẻ
rồi quay lại vẫn nằm trong cùng một lượt, và mỗi lần vào L2 phải trả lại 120 ms của `SLPOUT` cộng
thời gian camera khoá lại PLL. Nghỉ quá sớm là trả giá đánh thức nhiều hơn phần điện tiết kiệm.

**Danh sách nguồn đánh thức là danh sách đóng.** Chỉ năm thứ dưới đây được ghi lại mốc:

1. ToF đọc được khoảng cách trong `vision.present_mm` — **mỗi lượt poll**, không chỉ lúc qua cạnh
2. Chạm màn GT911. Cú chạm đánh thức một màn đang tắt **chỉ bật màn**, không tới màn hình nào:
   người chạm không thấy mình chạm vào đâu, và nếu cú chạm ấy tới màn thì chạm vào góc phải lúc
   màn tối là mở menu
3. Màn lấy mẫu đăng ký đang mở (`ui_kiosk_enrolling()`)
4. Một màn phủ kín đang mở, kể cả màn **Cập nhật** (§7.7) — màn này đọc từ trạng thái cập nhật chứ
   không từ lần vẽ, vì panel đang nghỉ không vẽ
5. `drv_tof_read_mm` trả lỗi **thật** — khác `ESP_ERR_TIMEOUT`, vốn chỉ là "chưa tới lượt đo" và
   xảy ra mỗi 100 ms. Lưới an toàn: cảm biến hỏng thì máy phải thức, không phải ngủ vĩnh viễn

**Màn của người vận hành dừng chấm công.** Lúc một màn phủ kín đang mở — Menu, Thêm người, Danh sách,
Cài đặt, Wi-Fi, Thiết bị — model nghỉ và chấm công dừng hẳn: không bản ghi, không mở cửa, không
chuông. `ai_task` trả khung về pool như lúc máy nghỉ, và `attend_task` bỏ những kết quả còn nằm trong
`q_result` từ trước lúc màn mở. Người thao tác menu đứng ngay trước camera, nên để chấm công chạy ngầm
là chấm chính họ, mở cửa giữa lúc họ gõ mật khẩu Wi-Fi, và chấm cả người đi ngang mà không ai thấy
kết quả vì menu che màn quét. Về `Scan` thì máy nhìn lại từ đầu (§4.5.5h.1). Giá phải trả: trong lúc
màn mở, tối đa `UI_ADMIN_IDLE_S` sau lần chạm cuối, không ai chấm công được ở máy ấy. Màn lấy mẫu là
ngoại lệ đã có: model vẫn chạy để chụp, chỉ đường nghiệp vụ im (§4.5.5h).

**Và các màn ấy tự đóng.** Menu, Thêm người, Danh sách, Cài đặt, Wi-Fi, Thiết bị, và màn lấy mẫu khi
đã hỏng hay đã xong, tự về `Scan` sau `UI_ADMIN_IDLE_S` (30 s) không chạm; màn lấy mẫu hỏng về như
bấm *Thoát*, màn đã xong về như bấm *Xác nhận*. Màn lấy mẫu đang chụp và màn Cập nhật không tự đóng,
vì chúng tự kết thúc. Thiếu luật này thì nguồn số 4 thành vòng tự nuôi: một menu bị bỏ mở giữ máy
thức mãi, và chấm công đứng theo nó.

**Đầu ra của model không nằm trong danh sách, và đây là luật.** Lấy `result.faces > 0` làm nguồn
đánh thức là vòng tự nuôi: bộ dò còn báo thấy mặt thì máy không bao giờ nghỉ, đúng hay sai cũng
vậy. Việc phát hiện có người là của cảm biến khoảng cách và của ngón tay, không phải của model.

**Bộ dò không được giữ thức, và đây là số đo nói ra điều đó.** Đo 18/09 với khuôn mặt
được gia hạn mốc nghỉ. Nhận mọi ứng viên thì 92 giây không ai đứng trước máy, ToF không ra một
dòng `presence on`, mà kiosk không hề nghỉ vì bộ dò nhấp nháy ra ứng viên `FACE_SMALL` và
`FACE_OUT_OF_FRAME`. Chỉ nhận khuôn mặt qua cổng `face_min_px` thì **80 giây, đúng một dòng `face in` và không bao giờ `face out`** — bộ dò bám một
vật trong khung đủ lớn để qua cổng và giữ máy thức liên tục. Kết luận: ở bố trí này camera
**không phân biệt được người với vật giống khuôn mặt** đủ tin để đem gác nguồn điện, còn cảm
biến khoảng cách thì có. Nên danh sách nguồn ở trên là danh sách đầy đủ, không có ngoại lệ cho
model — cả đánh thức lẫn giữ thức.

**Đổi lại, ToF phải chịu được nhiễu.** Lý do người ta muốn cho khuôn mặt giữ thức là một lỗi
thật: đo 18/09, `presence on at 228 mm` rồi `presence off at 65535 mm` **0,9 giây sau**, trong
khi camera còn nhận diện đúng người ấy thêm bốn giây — và 65535 là số `main` tự gán khi range
status khác 0, chứ không phải khoảng cách đo được. VL53L1X trả một **range status** cho từng
lượt đo: 0 hợp lệ, 1 sigma fail (có vật nhưng nhiễu), 2 signal fail (thường là trống), 4 ngoài
dải, 5 wraparound. Lấy **một mẫu** status khác 0 làm bằng chứng "hết người" là sai cỡ bài toán:
cổng này quyết định **có ai đứng đó hay không**, không phải đo khoảng cách chính xác. Vì vậy
`tof_task` đòi **`PRESENCE_AWAY_SAMPLES` mẫu liên tiếp** không thấy gì trong tầm rồi mới hạ cờ,
tức nửa giây ở nhịp 100 ms; dải trễ 60 mm của §5.3 lo chuyện khoảng cách dao động quanh ngưỡng,
còn bộ đếm này lo chuyện mẫu rớt.

**Giới hạn đã biết, và cách đỡ.** Nón nhìn của VL53L1X là 27°, hẹp hơn góc camera. Người đứng
lệch trục hoặc ngoài `present_mm` thì ToF không thấy, và ở L2 thì camera cũng đang ngủ nên không
ai thấy họ. Đường đỡ là **chạm màn** — nguồn đánh thức số 2 — và đó là lý do GT911 không được
ngủ theo. Với người thật sự đến chấm công thì ca này không xảy ra: đứng trước kiosk trong 70 cm
là nằm gọn trong nón. Ca hỏng thật đã gặp là **màn lấy mẫu đăng ký**, nơi người vận hành đứng
lùi ra — đã đỡ bằng nguồn số 3.

**Màn nghỉ sâu hơn mức tắt đèn.** Tắt đèn nền chỉ cắt dãy LED; bộ điều khiển ST7796 vẫn chạy dao
động, bơm điện tích VCOM và các tầng lái hàng/cột. `SLPIN` (0x10) tắt hẳn những thứ đó. Thành
phần `esp_lcd_st7796` trong `managed_components` **chỉ cài `disp_on_off`, không cài `disp_sleep`**,
nên `esp_lcd_panel_disp_sleep()` trả `ESP_ERR_NOT_SUPPORTED`; `drv_lcd` gửi thẳng `SLPIN`/`SLPOUT`
qua `esp_lcd_panel_io_tx_param`, đúng cách nó đã gửi VCOM và tần số khung ở §2.3A. Sửa
`managed_components` là cấm (CLAUDE.md §6). Trình tự theo datasheet: ngủ là `DISPOFF` → `SLPIN`,
thức là `SLPOUT` → **chờ 120 ms** → `DISPON`. 120 ms đó **trùng với lúc camera khoá lại PLL** nên
không cộng dồn vào thời gian đánh thức thấy được.

**Camera nghỉ bằng thanh ghi, không bằng `esp_camera_deinit()`.** Chân PWDN của OV5640 **không
nối vào GPIO nào** (§2.3), nên đường duy nhất là ghi `0x3008` bit 6 qua SCCB. Không được gỡ hẳn
driver: `deinit` trả lại hai đệm DMA 15.360 B ở RAM nội, mà §6.4 đo được mảnh liền lớn nhất của
heap chính chỉ còn **4 KB** — xin lại rất có thể trượt, và lúc đó camera chết hẳn chứ không phải
chậm. Lúc thức lại phải **bỏ vài khung đầu**: cảm biến cần khoá lại PLL và AEC, khung đầu ra
trong lúc đó không dùng được.

**Không dùng deep sleep, và chưa dùng light sleep.** Deep sleep mất phiên Wi-Fi và boot lại mất
~3 s, mà kiosk phải nhận lệnh từ server bất cứ lúc nào — loại. Light sleep tự động cần
`CONFIG_PM_ENABLE` với DFS, mà DFS đổi tần số APB, còn XCLK của camera lấy từ LEDC, SPI của LCD
và I2S của loa đều dẫn xuất từ APB: **chưa thử, chưa đo**, để riêng một lượt. Chân GPIO3 của
§2.3D vẫn giữ nguyên vai trò nguồn đánh thức RTC cho bản chạy pin sau này.

🔬 **Phải đo, chưa có số**: dòng thật ở bốn trạng thái (L0 sáng, L0 tối, L1, L2); thời gian
camera ra khỏi standby cho tới khung dùng được. Thời gian bật lại đèn nền **đã đo: 22 ms** kể từ
lúc ToF thấy người ở 52 mm.

---

## 6. Bộ nhớ và định dạng lưu trữ

### 6.1 Phân vùng Flash 16 MB (`partitions.prod.csv`)

```csv
# Name,     Type, SubType,  Offset,    Size,      Flags
nvs,        data, nvs,      0x9000,    0x6000,
otadata,    data, ota,      0xF000,    0x2000,
phy_init,   data, phy,      0x11000,   0x1000,
nvs_keys,   data, nvs_keys, 0x12000,   0x1000,   encrypted   # khoá mã hoá NVS
ota_0,      app,  ota_0,    0x20000,   0x2C0000,        # 2,75 MB  firmware A
ota_1,      app,  ota_1,    0x2E0000,  0x2C0000,        # 2,75 MB  firmware B
models_0,   data, 0x40,     0x5A0000,  0x240000,        # 2,25 MB  3 model của một runtime (slot A)
models_1,   data, 0x41,     0x7E0000,  0x240000,        # 2,25 MB  slot B — OTA model có rollback
assets,     data, spiffs,   0xA20000,  0x180000,        # 1.5 MB âm thanh WAV
storage,    data, littlefs, 0xBA0000,  0x400000,        # 4 MB  face DB + log chấm công offline
coredump,   data, coredump, 0xFA0000,  0x10000,
# còn trống: 0xFB0000 → 0x1000000 (~320 KB) dự phòng
```

**Vì sao slot OTA lên 2,75 MB và slot model xuống 2,25 MB.** Thư viện ESP-DL chiếm **858 KB**
flash khi link, cộng 21 KB `libfbs_model` (đo trên file map của app trial), so với 145 KB của
TFLM + esp-nn. Build kiosk profile `dev` đo được: **1.798.352 B** trên TFLM và **2.679.488 B** trên
ESP-DL — bản sau trượt slot 2 MB cũ. Bộ model thì co lại được: ảnh `models_0` của bộ `.espdl`
deploy là 2.160 KB, của bộ `.tflite` đối chứng 1.482 KB, không cái nào cần 3 MB. Nên mỗi slot model
trả 0,75 MB cho slot OTA liền trước nó. Ảnh ESP-DL `dev` còn biên **204 KB** (7%), ảnh model
ESP-DL còn **144 KB** — `check_sizes.py` của IDF và `pack_models_partition.py` đều kiểm cỡ theo
chính bảng này, nên vượt là fail lúc build chứ không phải lúc nạp.

Cách chia giữ nguyên offset của `assets`, `storage` và `coredump`, nên LittleFS — bảng mặt và log
chấm công — không mất. Bảng partition **không đi qua OTA được**: máy đang chạy phải nạp lại qua
USB bảng mới, cả hai slot app và slot model.

| Phân vùng | Chứa gì | Đọc bằng |
|---|---|---|
| `nvs` | Wi-Fi credential, device JWT, cấu hình, số serial — bố cục namespace ở §6.2.1 | `nvs_flash` |
| `nvs_keys` | Khoá AES để mã hoá `nvs`. Chỉ có tác dụng khi bật Flash Encryption | `nvs_flash_secure_init` |
| `models_0` / `models_1` | Header (magic, version, offset, sha256) + 3 file INT8 của một runtime: `.espdl` 2.160 KB hoặc `.tflite` 1.481 KB | `esp_partition_mmap` → `const void*`, **0 byte RAM**; ESP-DL chép trọng số từ đó sang PSRAM lúc nạp |
| `assets` | file WAV thông báo (`snd/ok.wav`, `snd/{vi,en}/`); font biên dịch thẳng vào app (§6.2.8) | SPIFFS, không ai ghi lúc chạy |
| `storage` | `db/faces.bin` (embedding), `log/attend.NNN` (append-only), `tmp/` — bố cục ở §6.2.3 | LittleFS (chống mất điện tốt hơn SPIFFS) |

### 6.2 Bố cục dữ liệu trên thiết bị

Phân vùng cho biết *chỗ nào rộng bao nhiêu*; phần này định nghĩa *bên trong mỗi chỗ có gì*. Không chốt trước các bảng dưới thì `sys_storage` sẽ bị viết chắp vá và mất dữ liệu khi cúp điện.

> **Luật truy cập bộ nhớ bền**: chỉ `sys_storage` được gọi `lfs_*`, `nvs_*`, `esp_partition_*`. Mọi component khác đi qua API công khai của nó. Vi phạm luật này là cách nhanh nhất để có hai nơi cùng ghi một file mà không ai giữ `m_littlefs`.

#### 6.2.1 NVS — cấu hình và bí mật

Bật **NVS encryption** (khoá nằm trong partition `nvs_keys`, bảo vệ bằng Flash Encryption).

| Namespace | Key | Kiểu | Ghi chú |
|---|---|---|---|
| `wifi` | `saved`, `ssid`, `pass` | blob / str | `saved` (blob `storage_wifi_saved_t`, layout ở `storage_format.h`) giữ năm mạng máy đã vào được, mạng dùng gần nhất trước, mỗi mạng một tên và mật khẩu (§7.6); chỉ ghi khi một mạng thật sự trả lời. `ssid`/`pass` là đường của console và của bản firmware chưa có `saved`: có thì lúc khởi động `net_wifi` đưa mạng ấy lên đầu `saved` rồi xoá hai khoá |
| `device` | `serial`, `jwt`, `jwt_exp`, `claim`, `mqtt_uri`, `mqtt_user`, `mqtt_pass`, `sntp_host`, `tz`, `roster_ver`, `pending` | str / u32 / blob | `jwt` là vé máy tự xin (§7.3), `claim` là mã nhận máy của lượt đăng ký đang chờ (§7.3), `jwt_exp` (u32, epoch giây) đọc từ claim `exp` của chính nó, token xoay vòng khi còn 7 ngày; `mqtt_user`/`mqtt_pass` chỉ để **ghi đè** trên bàn thử hay server khách tự dựng — vắng thì `net_mqtt` nối bằng `deviceId` cộng `jwt`; `sntp_host` là host hiệu chỉnh giờ, §4.9 xếp host vào loại một nguồn duy nhất nên `sys_time` **nhận qua tham số**, không gõ vào code, và vắng thì `main` lùi về `CONFIG_APP_SNTP_DEFAULT_HOST` (`pool.ntp.org`) — thiếu giá trị lùi ấy thì bản `prod`, không console, không bao giờ chỉnh giờ; `tz` là chuỗi POSIX (`ICT-7`) đi cùng đường đó; `roster_ver` (u32) là con trỏ hội tụ của §7.5, ghi **sau khi** áp xong một lệnh roster nên mất điện giữa chừng chỉ tốn một lần đẩy lại, và về 0 khi bảng mặt bị bỏ vì đổi model nhận diện (§6.2.4); `pending` (blob `storage_pending_t`) là danh sách người chờ chụp ở máy này, layout khai ở `storage_format.h`. Khoá `enroll_out` do firmware có nút xoá ở máy để lại bị xoá ở lần khởi động đầu, nên yêu cầu nằm trong đó không bao giờ được gửi |
| `model` | `active_slot` (u8: 0/1), `version` (str), `sha256` (blob 32B) | | chọn `models_0` hay `models_1` |
| `sys` | `boot_count` (u32), `last_ota_result` (u8), `fw_valid` (u8), `rtc_ntp_set` (u8), `seed_ver` (u32), `ota_to` (str ≤ 32) | | `ota_to` là phiên bản firmware máy vừa khởi động lại để lên, ghi ngay trước `esp_restart()` của OTA và xoá ở lần khởi động kế tiếp: đúng phiên bản ấy thì màn quét nói "Đã cập nhật lên x.y.z", khác thì máy báo `OTA_ROLLED_BACK` với phiên bản bị bỏ (§7.7). `boot_count` dùng sinh `local_id`, và có bản thứ hai ở `log/boot.bin` vì mất NVS không được làm nó đếm lại (§6.2.5); `last_ota_result` là **cái chốt chống lặp** của A/B model — 0 không có gì đang thử, **1 vừa đổi `active_slot` và chưa được chứng minh**, 2 slot ấy nạp được, 3 nó hỏng và máy đã quay về. Không có chốt này thì hai slot cùng hỏng sẽ đá qua đá lại mãi mãi, vì mỗi lần boot đều thấy "model không nạp được" và đều kết luận "chắc slot kia tốt hơn". `rtc_ntp_set` = 1 khi DS3231 đã từng được một lần SNTP đặt lại. **Tầng nối dây ghi khoá này, không phải `sys_time`**: §4.5.4 cấm phụ thuộc ngang tầng nên L2 `sys_time` không gọi được L2 `sys_storage` (§6.2.5). `seed_ver` là số hiệu bộ gieo đang nằm trên thiết bị, xem luật ngay dưới bảng |
| `ui` | `brightness` (u32, %), `volume` (u32, %), `lang` (str: `vi` / `en`) | | không nhạy cảm, cho phép sửa từ màn hình cài đặt. `lang` vắng mặt, rỗng, hay mang giá trị lạ đều rơi về `vi` (§3.1 CLAUDE.md luật 4) — một mã ngôn ngữ gõ sai phải ra màn hình đọc được, không phải màn hình trống |
| `vision` | `face_min_px` (u32), `guide_min` (u32, %), `surface_min` (u32, ‰), `present_mm` (u32, mm) | | `face_min_px`, `guide_min` và sàn độ nét `surface_min` của §4.5.5d cộng ngưỡng "có người" của §2.3D: boot đầu gieo từ `Kconfig` của `svc_vision`, `SET_CONFIG` đổi `face_min_px` và `present_mm`. Ba ngưỡng của model không nằm ở NVS: chúng đi trong ảnh model (§6.2.2), và `SET_CONFIG` không chạm tới chúng |
| `attend` | `dedup_min` (u32, phút), `allow_no_spoof` (u8) | | hai quyết định nghiệp vụ của §4.5.5f; boot đầu gieo từ `Kconfig` của `svc_attendance` theo đúng luật của `vision`, đổi bằng `SET_CONFIG`. `allow_no_spoof` chỉ để bàn thử chạy khi ảnh model chưa có nhánh spoof, mặc định 0 |

**`device/serial` là danh tính, không phải bí mật.** Thiếu khoá thì `sys_storage` dựng
`deviceId` từ MAC nhà máy: `kiosk-` cộng 12 hex thường của `esp_efuse_mac_get_default`, 18 ký
tự, lọt `^[A-Za-z0-9_-]{4,32}$` mà `attendance_record.schema.json` đòi; NVS có khoá thì khoá
thắng, đúng đường `device/tz` đè lên `CONFIG_SYS_TIME_TZ`.

Chỗ khác `wifi/pass` nằm ở hậu quả khi sai. Server khử trùng bằng `unique(deviceId, localId)`
(§4.6), nên `deviceId` đổi một lần là mọi bản ghi cũ mồ côi — không trùng, không mất, chỉ là
không ai nối được chúng với thiết bị nữa. eFuse do Espressif nung sẵn và **`erase-flash` không
chạm tới**, nên một board giữ nguyên tên qua cả lần xoá sạch NVS. Cái giá là
`kiosk-a1b2c3d4e5f6` không đọc ra nghĩa; tên cho người đọc nằm ở bảng device của backend (§4.6),
vì tên đổi được còn khoá khử trùng thì không.

**`device/mqtt_uri` mang cả scheme trong một chuỗi.** `esp-mqtt` nhận thẳng URI, nên đổi môi
trường là đổi một giá trị chứ không sửa dòng code nào:

```
bàn      mqtt://192.168.x.x:1883          không TLS, ghi đè bằng NVS
thật     mqtts://mqtt.cckiosk.io.vn:8883  TLS, cert CA nhúng trong firmware (§7.2)
```

Hai dòng ấy khác nhau **cả scheme**, nên một cặp địa chỉ với cổng sẽ đẩy scheme sang khoá thứ ba
hoặc bắt suy ra từ số cổng — suy từ cổng là lỗi âm thầm đắt nhất ở đây: gõ nhầm một chữ số là
kiosk gửi dữ liệu chấm công **không mã hoá** mà không gì kêu lên. Hai chốt chặn đi kèm đều nằm
ở lúc biên dịch: giá trị lùi là `Kconfig` của `net_mqtt`, vì máy chủ là của bên bán nên mọi máy
xuất xưởng trỏ về cùng một chỗ và NVS chỉ ghi đè khi khách tự dựng server riêng (§7.3); và bản
`prod` **từ chối mọi URI không bắt đầu bằng `mqtts://`** — `CONFIG_NET_MQTT_REQUIRE_TLS=y`
nằm trong `sdkconfig.prod`, không nằm trong trí nhớ người build.

**Chuỗi rỗng tính là vắng mặt.** Mọi nơi đọc một khoá `str` của bảng trên phải coi độ dài 0
giống hệt `ESP_ERR_NVS_NOT_FOUND` rồi rơi về giá trị lùi. NVS giữ được chuỗi rỗng, nên phân biệt
"có khoá" với "có giá trị" là phân biệt sai: `net_provision` hỏi `device/jwt` để biết còn phải
đăng ký hay không (§7.3), và một khoá rỗng đọc ra `ESP_OK` sẽ khiến nó tưởng đã có token rồi
**bỏ hẳn bước đăng ký, không một dòng log**.

**Ghi NVS trên bàn đi qua console, không qua ảnh phân vùng.** `main/app_console.c` nhận
`set`/`get`/`del` trên USB rồi ghi qua `sys_storage`, nên không giá trị bí mật nào phải tồn tại
dưới dạng file. `set` ghi chuỗi, trừ khoá đang giữ một số u32 thì nó đọc giá trị là số thập phân
và ghi u32: chuỗi đè lên khoá số thì `get_u32` trả `TYPE_MISMATCH` và lần khởi động sau gieo lại
giá trị mặc định. `del` có mặt vì thiếu nó thì cách duy nhất để dọn một khoá là đặt chuỗi rỗng,
tức tạo ra đúng trạng thái mà luật ngay trên phải đi vá. `Kconfig` của nó mặc định tắt và chỉ
bật ở `sdkconfig.dev` với `sdkconfig.bench`, nên bản `prod` không biên dịch một dòng nào — một
cờ lúc chạy thì không đủ, vì cờ ấy nằm trong chính NVS mà console ghi được.

`nvs_partition_gen.py` bị loại vì nó ghi đè **cả phân vùng**: vé, mã nhận máy, năm mạng đã lưu,
`roster_ver` và danh sách chờ chụp đi theo, tức máy phải đăng ký lại và chờ người duyệt chỉ vì
đổi một địa chỉ. `sys/boot_count` — nửa cao của mọi `local_id` — cũng đi theo; bản ở
`log/boot.bin` giữ cho số ấy không đếm lại (§6.2.5), nhưng đó là lưới đỡ, không phải đường đi.
Đường nạp ngoài hiện trường không dùng console — xem §7.3.

**Gieo một lần là không đủ: bộ gieo phải có số hiệu.** Luật "boot đầu gieo, sau đó NVS sở hữu"
đúng cho giá trị người vận hành đã đặt, nhưng nó khoá luôn cả những thiết bị **chưa ai đặt gì**:
một phép đo mới đổi `Kconfig` thì thiết bị đã boot một lần vẫn giữ số cũ, im lặng, mãi mãi.
Đây không phải giả định — board dev giữ `vision.live_min` = 500‰ suốt từ trước E8-T12 trong khi
firmware gieo 750‰, tức ngưỡng chống giả mạo thấp hơn số đo được **250‰** mà không log nào kêu.

Nên `main` giữ một hằng `APP_SEED_VER` cạnh bảng gieo và so với `sys.seed_ver` của thiết bị:
thiếu khoá hoặc số của thiết bị nhỏ hơn thì **gieo đè toàn bộ bảng** rồi ghi số mới; bằng nhau
thì giữ nguyên đúng như luật cũ. Nâng `APP_SEED_VER` là cách duy nhất một phép đo mới đi tới
thiết bị đã chạy, và cái giá của nó là **mọi giá trị `SET_CONFIG` đã đặt bị ghi đè một lần** —
vì vậy chỉ nâng khi con số trong `Kconfig` thật sự đổi, không nâng theo phiên bản firmware.

**Không để dữ liệu sinh trắc trong NVS.** NVS là key-value nhỏ, ghi nhiều sẽ mòn; embedding nằm ở LittleFS.

**Blob `pending` của `device` giữ danh sách chờ chụp (§7.5).** Nó mở đầu bằng `magic` rồi `count`,
và chỉ được ghi khi danh sách đổi, tức vài lần mỗi ngày, không theo nhịp giây. Một blob có kích
thước hoặc `magic` khác layout bị bỏ qua như vắng khoá, tức một danh sách rỗng, và lượt đồng bộ
lại kế tiếp của máy chủ đổ lại đủ người: heartbeat khai số đang giữ, máy chủ thấy lệch thì phát
lại cả danh sách (§9.23).

| Blob | Byte | Nội dung |
|---|---|---|
| `pending` = `storage_pending_t`, 2.312 B | 0–3 `magic` `'PND2'`, 4 `count`, 5–7 chừa, rồi 64 × 36 B | mỗi dòng: `employee_id` u32, `name` char[32] |

`pending` chứa 64 người (§7.5). Đầy rồi thì `ASSIGN` kế tiếp không vào danh sách nhưng vẫn được
đếm — `roster_ver` vẫn tiến — và máy báo `ROSTER_REJECTED`, qua đúng cái van một phút mỗi loại
sự kiện mà mọi sự kiện lỗi khác đi qua. Trong RAM, danh sách chính là ảnh blob ấy, nằm ở PSRAM.

**Blob `saved` của `wifi` giữ năm mạng đã vào được (§7.6).** Cùng khuôn `magic` rồi `count`; một blob
lệch layout đọc như vắng khoá, tức máy không nhớ mạng nào và hiện màn chọn Wi-Fi. Nó chỉ được ghi
khi một mạng vừa trả lời hay vừa bị quên, tức vài lần trong đời một máy.

| Blob | Byte | Nội dung |
|---|---|---|
| `saved` = `storage_wifi_saved_t`, 498 B | 0–3 `magic` `'WFS1'`, 4 `count`, 5–7 chừa, rồi 5 × 98 B | mỗi mạng: `ssid` char[33], `pass` char[65], cả hai kết thúc bằng 0; mật khẩu rỗng là mạng mở; dòng 0 là mạng dùng gần nhất |

#### 6.2.2 Partition `models_0` / `models_1` — định dạng ảnh model

```
offset 0x0000  header 256 B
   +0x00  magic       'MDLS'            (4B)
   +0x04  format_ver  u32               (4B)
   +0x08  count       u32  ≤ 3          (4B)
   +0x0C  built_at    u32  epoch giây   (4B)
   +0x10  entry[0..2] mỗi entry 64 B:
             name[16]      "detect" | "spoof" | "recog"
             offset  u32   tính từ đầu partition
             size    u32
             sha256  [32]
             in_h u16, in_w u16
             arena_hint u32              # arena model này chạy trong (byte); 0 = chưa đo
   +0xD0  threshold[0..2] u16 ‰          # ngưỡng của entry cùng số thứ tự
   +0xD6  reserved                       (38B)
   +0xFC  crc32 của 0x00..0xFB           (4B)

offset 0x0100  detect   .tflite | .espdl
offset ...     spoof    (căn 16 B — ESP-NN đọc trọng số căn lề, ESP-DL không phải chép lại)
offset ...     recog    (căn 16 B)
```

**Payload là `.tflite` hoặc `.espdl`, nhận theo magic của chính file.** `.tflite` mang `TFL3` ở
byte 4, `.espdl` mang `EDL2` ở byte 0; `sys_storage_model_find()` nhận cả hai và từ chối mọi thứ
khác. **Một ảnh chỉ chứa file của một runtime**, và mặt tiền của runtime đang biên dịch từ chối
entry mang magic của runtime kia kèm log — nạp nhầm ảnh TFLM cho firmware ESP-DL là lỗi lúc
`ai_engine_init`, không phải một graph đọc rác. Runtime không đổi byte nào của header, nên ảnh TFLM
cũ vẫn đọc được bằng firmware TFLM mới. `in_h`/`in_w` vẫn là cỡ đầu vào của graph; `arena_hint` của
entry `.espdl` là **0**, vì ESP-DL tự lập kế hoạch bộ nhớ (§3.8).

`sys_storage_models_open()` mmap toàn bộ partition một lần và kiểm crc header; `sys_storage_model_find()` tra theo `name` rồi trả `base + entry[i].offset` **cùng `arena_hint`** cho `ai_engine`. Tra theo tên chứ không theo vị trí, nên `count` nhỏ hơn 3 vẫn hợp lệ: khi một nhánh chưa có model, ảnh chỉ chứa những nhánh đã có và các entry còn lại để 0. **Verify sha256 chỉ chạy ngay sau OTA**, không chạy mỗi lần boot — băm 1.7 MB tốn ~200 ms mỗi lần khởi động mà không đổi lại được gì.

`arena_hint` là **số byte của arena mà model đó chạy trong**, không phải phần riêng của nó. Hai nhánh dùng chung một `MicroAllocator` thì cả hai entry ghi **cùng một** con — tổng của nhóm — và `ai_engine` cấp `max` trên từng nhóm; §3.8 nói vì sao `max` đúng và vì sao không thêm field `arena_group`. Nhóm nào chung arena là hằng số kiến trúc khai ở `ai_engine` (§4.5.5c), không nằm trong ảnh.

**Ngưỡng của model đi trong chính ảnh model.** `threshold[i]` là ngưỡng vận hành của entry `i`, tính
bằng phần nghìn: `detect` mang `detect_min`, `spoof` mang `live_min`, `recog` mang `match_min`. Ngưỡng
là tính chất của trọng số, không của firmware hay của chỗ đặt máy: đổi model mà giữ ngưỡng cũ là chạy
một con số đo cho model khác mà không gì báo, và lùi ngăn model mà ngưỡng đứng yên cũng vậy. Nằm trong
ảnh thì OTA model mang ngưỡng của nó, lùi ngăn là lùi luôn ngưỡng, và đổi ngưỡng là phát một bản models
mới chứ không build lại firmware. Ba ngưỡng này không lên dashboard: hạ `match_min` là người lạ mở được
cửa, hạ `live_min` là ảnh chụp lọt qua. Số đi từ `quant.yaml` qua `quant-deploy` vào `meta.json` và
lock (§4.9); `quant-deploy` từ chối khoá một nhánh chưa khai ngưỡng, nên entry có mặt mà ngưỡng 0 là ảnh
hỏng và `pack` không bao giờ ghi nó.

Ngưỡng đưa `format_ver` lên **2**, và firmware chỉ nhận định dạng 2 (`STORAGE_MODELS_VER_OLDEST`): ảnh
định dạng 1 không mang ngưỡng, nên `sys_storage` từ chối nó như một ảnh hỏng và máy lùi về ngăn kia,
chứ không chạy model với ngưỡng nào khác ngưỡng đo cho chính nó. Firmware cũ từ chối ảnh định dạng 2 (`sys_storage_models_open`
trả `ESP_ERR_INVALID_CRC`) rồi lùi về ngăn cũ, nên bản models định dạng 2 khai `minFwVersion` là firmware
đầu tiên đọc được nó (§7.7).

Ảnh do `ml/src/facepipe/export/pack_models_partition.py` gộp: nó đọc `contracts/models.lock.json` để biết nhánh nào đang deploy, đối chiếu sha256 và `meta.json` của từng nhánh, từ chối lock trộn hai runtime, rồi ghi header + ba khối. `ml/scripts/50_pack_and_flash.sh` gọi nó và ghi kết quả xuống **cả `models_0` lẫn `models_1`**
bằng `parttool.py`: sau một lần OTA model, máy đọc ngăn mà `model/active_slot` chỉ, nên nạp riêng
`models_0` là nạp vào ngăn máy có thể không đọc, và phép đo trên bàn âm thầm chạy bộ model cũ.

**So hai phiên bản model không được sửa contract.** Cả hai script nhận `--lock <file>`; mặc định là `contracts/models.lock.json`, tức bản đang deploy. Lock thí nghiệm nằm ở `ml/artifacts/<nhánh>/`, hoặc `ml/artifacts/device/locks/<bộ>/` khi nó gom cả ba nhánh — chỗ đã gitignore — chứ không ở `contracts/`, vì nó không phải hợp đồng mà là một lần đo; `50_pack_and_flash.sh --lock --models-dir` đóng ảnh từ đó, và ghi `models_0` bằng chính bước `--port` của nó chứ không `esptool` tay. `contracts/models.lock.json` giữ bộ `.espdl` deploy, **cùng runtime** với `AI_RUNTIME` mặc định của firmware, và hai thứ đổi trong hai commit liền nhau: lock và firmware mặc định mà lệch runtime thì ảnh đóng ra bị `ai_engine` từ chối. Bộ `.tflite` đối chứng là lock thí nghiệm `ml/artifacts/device/locks/tflm/`: Q1 TFLite của chính ba run trên `contracts/models.lock.json`, cùng `arena_hint` đo trên board, do `make runtime-image` đóng (§3 lớp 5); bộ cùng-model đo 23/09 (`1616` / `1050` / `1750`) nằm ở `locks/tflm_same/`. Nhờ vậy đo bản B là trỏ `--lock` sang file khác rồi flash lại `models_0`, không đụng `contracts/` và không build lại firmware: `ai_engine` đọc kích thước đầu vào từ chính graph và arena từ `arena_hint`, nên hai bản khác kích thước dùng cùng một binary. Giữ **cả hai** bản trên flash cùng lúc thì cần chọn slot lúc boot bằng `nvs:model/active_slot`, và đó là việc của E13-T2.

**Đổi runtime của kiosk bàn là một lệnh.** `make kiosk-runtime RUNTIME=tflm|espdl PORT=…` build
profile `bench` của runtime ấy — TFLM là `bench_tflm` — đóng ảnh model từ lock của runtime ấy
(`contracts/models.lock.json` cho ESP-DL, `locks/tflm` cho TFLM), rồi ghi bootloader, bảng phân vùng,
otadata, app và **cả hai** ngăn model trong một lần chạy esptool: không lần khởi động nào gặp app của
runtime này với ảnh của runtime kia, thứ `ai_engine` từ chối và `app_boot` đáp bằng lùi ngăn. Đổi
runtime là đổi model nhận diện, nên bảng mặt mang nhãn model khác bị bỏ lúc khởi động (§7.5): sang
TFLM thì máy chưa nhận ra ai cho tới khi lấy mặt lại, về ESP-DL thì server gửi lại bộ mẫu của model
ESP-DL.

**A/B model**: `nvs:model/active_slot` quyết định dùng partition nào. OTA ghi vào slot *không* active → verify sha256 → đổi `active_slot` → reboot. Nếu boot sau đó lỗi (`ai_engine_init` fail) thì `app_main` trả `active_slot` về giá trị cũ và reboot lại. Rollback model độc lập với rollback firmware.

**`fwVersion` phải so sánh được, nên nó là `MAJOR.MINOR.PATCH`.** Không đặt `PROJECT_VER`
thì ESP-IDF lấy `git describe`, ra chuỗi kiểu `4a98339-dirty` — chuỗi ấy **nói được máy đang
chạy commit nào nhưng không nói được cái nào mới hơn**, mà `minFwVersion` của
`ota_manifest.schema.json` tồn tại đúng để trả lời câu ấy: chặn một ảnh model mới rơi xuống
firmware quá cũ để đọc nó. So hai chuỗi băm thì không chặn được gì.

Nguồn duy nhất là `PROJECT_VER` trong `firmware/CMakeLists.txt` (§4.9), từ đó `esp_app_desc_t`
mang đi khắp nơi: heartbeat, trang *Thiết bị của tôi*, và phép so của OTA. **Truy vết vẫn còn
nguyên mà không cần nhét băm git vào chuỗi version**: `esp_app_get_elf_sha256()` định danh
chính xác bản build, và nó không phải là thứ đem ra so lớn bé nên hai vai không giẫm nhau.

**`modelVersion` thì ngược lại — nó là danh tính, không phải thứ tự.** §6.2.2 đã chốt: gặp
embedding của model khác thì **từ chối**, chứ không so xem cái nào mới hơn, vì hai không gian
vector khác nhau thì không có "mới hơn". Nên `modelVersion` giữ nguyên dạng băm; chỉ `fwVersion`
mang số hiệu có thứ tự.

#### 6.2.3 LittleFS (partition `storage`, 4 MB) — bố cục file

```
/lfs
├── db/
│   ├── faces.bin          # bảng embedding, bản ghi cố định 576 B
│   ├── faces.bin.tmp      # chỉ tồn tại giữa chừng khi ghi 2 pha
│   └── faces.bin.bak      # bản ngay trước, để cứu khi faces.bin hỏng
├── log/
│   ├── attend.000         # append-only, xoay vòng khi > 256 KB
│   ├── attend.001
│   ├── cursor.bin         # đã đồng bộ tới file nào, offset nào
│   └── boot.bin           # bản thứ hai của sys/boot_count, nửa cao của local_id
├── voice/                 # <employeeId>_<16 hex sha256>.wav, tên đọc sẵn, trần 1 MiB (§7.8)
└── tmp/                   # ảnh crop tạm cho enroll — XOÁ SẠCH mỗi lần boot
```

Chọn LittleFS chứ không SPIFFS vì LittleFS có copy-on-write + `rename` nguyên tử, chịu được mất điện giữa lúc ghi. SPIFFS không.

#### 6.2.4 `db/faces.bin` — header 32 B + bản ghi 576 B

**Header file (32 B, ở đầu file)** — `format_ver` = **3**:

| Offset | Kích thước | Trường |
|---|---|---|
| 0 | 4 | `magic` = `'FDB1'` |
| 4 | 2 | `format_ver` u16 = 3 |
| 6 | 2 | `record_size` u16 = 576 |
| 8 | 4 | `record_count` u32 (kể cả bản ghi đã xoá mềm) |
| 12 | 8 | `updated_at` i64 epoch ms |
| 20 | 8 | `model_tag` u8[8] — 8 byte đầu `sha256` của entry `recog` trong header ảnh model (§6.2.2): model nhận diện đã sinh ra mọi embedding trong file. Tám byte 0 là bảng chưa gắn model |
| 28 | 4 | `crc32` của byte 0..27 |

**Bản ghi (576 B mỗi cái)**

| Offset | Kích thước | Trường | Ghi chú |
|---|---|---|---|
| 0 | 4 | `magic` = `'FACE'` | bắt lệch offset |
| 4 | 4 | `employee_id` u32 | |
| 8 | 2 | `template_idx` u16 | 1 người nhiều template; một lần chụp dùng dải 0–2 hoặc 3–5, dải kia giữ mẫu cũ cho tới lúc chụp xong (§7.5) |
| 10 | 1 | `quality` u8 | 0–255; mẫu chụp tại máy mang 255 |
| 11 | 1 | `flags` | bit0 active, bit1 deleted (xoá mềm), bit2 unreported (chụp tại máy, broker chưa ack) |
| 12 | 4 | `scale` f32 | hệ số dequant cho embedding int8 |
| 16 | 512 | `embedding` int8[512] | |
| 528 | 8 | `updated_at` i64 | epoch ms; mẫu chụp tại máy mang giờ **bắt đầu phiên chụp**, chung cho cả phiên |
| 536 | 32 | `name` char[32] | UTF-8, có `\0` cuối; rỗng thì màn hình hiện mã số |
| 568 | 4 | `reserved` | chừa chỗ để thêm trường mà không phá format |
| 572 | 4 | `crc32` | băm byte 0..571 |

1.000 bản ghi (`CONFIG_FACEDB_MAX_RECORDS`) = **576 KB**, thoải mái trong 4 MB. Một lần chụp tại máy giữ 3 mẫu,
và một lần lấy lại mẫu giữ thêm dải kia cho tới lúc chụp xong, nên bảng chứa khoảng **333 người** chụp ở
chính cửa ấy; mẫu lan từ cửa khác cũng là 3. Cần hơn thì tăng `CONFIG_FACEDB_MAX_RECORDS`, và hàng đợi
roster (§5.3) lớn theo nó.

**Vì sao tên nằm trên thiết bị, không chỉ ở server.** Kiosk phải nói được "Chào anh Việt" ngay
lúc mở cửa, kể cả khi mất mạng — mà mất mạng là trạng thái §6.2.6 coi là bình thường. Một mã số
trên kính không nói với ai điều gì. 32 byte UTF-8 đủ cho một tên tiếng Việt viết đủ dấu, và
`record_size` vẫn chia hết cho 8 nên embedding giữ nguyên căn lề 8 byte mà kernel PIE cần
(§4.5.5g). Tên **không** vào phép so khớp: nó chỉ là nhãn đi kèm bản ghi.

Lưu **int8 + scale** chứ không float32: giảm 4 lần dung lượng và 4 lần RAM cache, mất < 0.3% accuracy khi so cosine. Bảng nạp nguyên vào PSRAM lúc boot; `faces.bin` chỉ là bản bền.

Xoá nhân viên = đặt `flags.deleted`, **không dồn file**. Nén thật chỉ chạy khi tỉ lệ bản ghi chết > 30%, làm bằng ghi 2 pha.

`flags.unreported` biến bảng thành hàng đợi của báo cáo đăng ký (§7.5). Đồng bộ lại toàn phần
(`REPLACE_ALL`) **giữ** mẫu còn mang bit này, vì đó là phiên chụp của chính máy mà server chưa
thấy; chỉ lần xoá khi vé chết (§7.3 bước 6) và lần đổi model nhận diện (dưới đây) mới bỏ cả
chúng. Vì cùng lý do, một mẫu máy chủ đẩy xuống (`UPSERT`) **không ghi đè** mẫu còn mang bit này
ở cùng `(employee_id, template_idx)`: máy giữ phiên của mình, báo nó lên, và máy chủ trả lời theo
bước 4 của §7.5. Lệnh bị nhường ấy vẫn được đếm, vì gửi lại nó cũng chỉ gặp đúng mẫu ấy.

**Header ghi model nhận diện đã sinh ra bảng, và bảng chỉ sống với đúng model ấy.** Hai model
nhận diện khác nhau cho hai không gian embedding khác nhau, nên một bảng của model cũ không còn
so được với khuôn mặt nào (§7.5). Lúc khởi động, ngay sau khi nạp bảng và trước khi task nào
được so khớp, máy đối `model_tag` với entry `recog` của ảnh model đang chạy:

| Bảng mang | Máy làm gì |
|---|---|
| đúng tag của model đang chạy | giữ nguyên |
| tám byte 0 — bảng mới, hoặc file `format_ver` 2, cùng bản ghi nhưng header chưa có tag | đóng dấu tag của model đang chạy: chỉ model ấy có thể đã sinh ra bảng, nên mẫu được giữ |
| một tag khác | bỏ **mọi** mẫu, kể cả mẫu chưa báo, rồi đóng dấu tag mới. Máy đặt `device/roster_ver` về 0 (§6.2.1) **trước**, rồi mới ghi bảng xuống: mất điện giữa hai bước thì lần khởi động sau lại thấy tag lệch và làm lại, không bao giờ để lại một bảng rỗng đi kèm số hiệu cũ. Heartbeat khai 0, máy chủ đồng bộ lại, và với tag khác thì gửi `ASSIGN` thay cho `UPSERT` |
| ảnh model không có entry `recog` | không đụng bảng |

`embeddingVersion` mà kiosk khai — trong heartbeat, lúc từ chối một `UPSERT` khác model, và trên
từng mẫu nó báo lên — đều đọc từ `model_tag` của bảng, viết thành `recog-` cộng 16 chữ hex
thường của tám byte ấy. Sau bước đối chiếu trên, tag của bảng chính là model đang chạy; còn một
mẫu báo lên thì mang model đã chụp nó, không phải model đang chạy lúc gửi. Một `UPSERT` mang
`embeddingVersion` khác tag ấy bị từ chối kèm `ROSTER_REJECTED` và vẫn được đếm, như mọi lời từ
chối mà gửi lại không chữa được.

**Một file `format_ver` 2 được đọc và đóng dấu, không bị bỏ; một firmware chỉ biết format 2 thì
không đọc được file format 3.** Nên dấu đầu tiên chỉ được ghi xuống khi bản firmware đã được giữ:
máy khởi động thường thì ghi ngay, còn bản đang chạy thử (§7.7) ghi lúc nó tự xác nhận. Một lần
bootloader lùi về bản cũ vì thế không gặp file nó không đọc được — trừ khi chính 30 giây chạy
thử ấy có một lượt ghi bảng khác, vd. lượt đồng bộ lại, rồi bản mới hỏng; ca ấy bản cũ gặp đúng
luật của đoạn dưới.

**Bảng trên flash không đọc được thì máy mở bảng rỗng và xin lại cả danh sách, không chạy mù.**
Ba ca dẫn tới đây: `format_ver` của một firmware mới hơn (ca vừa nói), cả `faces.bin` lẫn
`faces.bin.bak` hỏng kiểm tra, và file lớn hơn sức chứa của bản build đang chạy. `svc_facedb` vẫn mở
với bảng rỗng và nói lý do; máy đặt `device/roster_ver` về 0 **trước** mọi việc khác, như ca tag
lệch ở bảng trên, phát `STORAGE_FAULT` rồi chạy tiếp. Heartbeat khai 0 nên máy chủ đồng bộ lại cả
danh sách (§9.23), và cổng số phiên bản ở đó giữ mọi lệnh đếm tăng cho tới lượt `REPLACE_ALL`, nên
không lệnh lẻ nào ghi một bảng thiếu người đè lên file cũ. Dấu tag lúc khởi động không được ghi
xuống trong ca này, nên file cũ còn nguyên tới lần ghi bảng đầu tiên sau lượt đồng bộ. Không chọn
"khoá bảng chờ người": máy chủ tự hội tụ mỗi khi số của cửa lệch số nó giữ, nên từ chối mà không
đếm là một vòng đồng bộ lại không bao giờ dừng, còn đếm thì cửa khai khớp trong khi bảng rỗng.
Cùng luật áp cho file **vắng** mà `roster_ver` khác 0, vd. phân vùng `storage` bị format lại:
số hiệu chỉ có nghĩa khi đi cùng một bảng nạp được.

#### 6.2.5 `log/attend.NNN` — header 32 B + bản ghi 48 B, chỉ ghi thêm

Header file **giống hệt khuôn của `faces.bin`** (magic `'ALG1'`, `record_size` = 48), ghi một lần lúc tạo file. Dùng chung khuôn để `sys_storage` chỉ cần một hàm đọc/ghi header.

**Bản ghi (48 B mỗi cái)**

| Offset | Kích thước | Trường |
|---|---|---|
| 0 | 4 | `magic` = `'ATTD'` |
| 4 | 8 | `local_id` u64 = `(boot_count << 32) \| seq` |
| 12 | 4 | `employee_id` u32 |
| 16 | 8 | `ts` i64 epoch ms |
| 24 | 1 | `direction` (0 = IN, 1 = OUT) |
| 25 | 2 | `match_score` Q8.8 |
| 27 | 2 | `liveness_score` Q8.8 |
| 29 | 1 | `flags` (bit0 đã mở cửa, bit1 thu lúc mất mạng, bit2 giờ chưa đồng bộ NTP) |
| 30 | 2 | `model_version` u16 = 16 bit thấp của `crc32` header ảnh ở ngăn model đang chạy, tức bốn chữ số hex cuối của digest `img-…` mà heartbeat khai (§4.6); 0 khi không mở được ảnh. Server kiểm theo hợp đồng nhưng không lưu |
| 32 | 12 | `reserved` |
| 44 | 4 | `crc32` |

4 MB / 48 B ≈ **87.000 bản ghi** — thừa cho vài tháng mất mạng liên tục.

**`local_id` sinh từ `boot_count` ghép với số thứ tự trong phiên, và không bao giờ được lặp.**
Server dùng đúng trường này làm khoá chống trùng (`unique(deviceId, localId)`), nên một
`local_id` lặp lại là một lượt chấm công mới bị nuốt như bản trùng, không một dòng báo. Mất điện
không đụng tới số đếm. Mất NVS thì có: `sys_storage` xoá NVS khi gặp `NO_FREE_PAGES` hay
`NEW_VERSION_FOUND`, `erase-flash` xoá cả flash, và bật mã hoá NVS (E13-T3) bắt đầu từ một NVS
trống. Nên số đếm đứng ở ba chỗ:

- **Hai bản trên máy.** NVS `sys/boot_count` và `log/boot.bin` (bảng dưới) giữ cùng một số, ghi
  lại mỗi lần khởi động. Lúc khởi động `sys_storage` lấy số lớn nhất trong hai bản ấy và nửa cao
  của bản ghi cuối mỗi file `attend.NNN` còn lại, rồi cộng một. Mất NVS thì `boot.bin` giữ số;
  mất NVS ngay ở lần khởi động đầu chạy firmware có `boot.bin` thì log giữ.
- **Server.** Lời 200 cấp vé ở bước 4 của §7.3 mang `highestBoot`: nửa cao lớn nhất trong các
  `localId` và các `seq` sự kiện (§4.6) server đang giữ của máy ấy, 0 khi chưa có — tính cả sự
  kiện vì máy khởi động nhiều lần mà không ai chấm công thì chỉ sự kiện mang số khởi động mới
  nhất. Máy có số đếm **nhỏ hơn** thì nhảy lên
  `highestBoot + 1` và ghi cả hai bản. Bằng thì không nhảy: đó là máy bị thu hồi rồi được duyệt
  lại ngay trong lần khởi động đang gửi lên những số ấy, và nhảy giữa chừng làm `svc_sync` tưởng
  bản ghi chưa có giờ của chính lần khởi động này là của lần trước. Mất NVS là mất vé, nên máy
  mất số đếm luôn phải qua bước này; `erase-flash` xoá cả LittleFS nhưng cũng xoá bảng mặt, nên
  trước lần duyệt ấy máy không nhận ra ai và không sinh bản ghi nào.

Còn hở, nói rõ: máy mất NVS ở đúng lần khởi động đầu tiên chạy firmware có `boot.bin`, mà mọi
file log của nó đều rỗng và bảng mặt vẫn còn, thì những lượt chấm công làm ra trước lần duyệt lại
có thể trùng số đã gửi.

**Nguồn giờ của `ts`, và khi nào bật bit2.** DS3231 (§2.3H) là nguồn giờ **chính**: `sys_time`
đọc nó lúc boot và đặt giờ hệ thống ngay, trước khi có Wi-Fi. Đó là lý do nhánh này không còn
là tuỳ chọn — cửa sổ hỏng là mất điện xong có điện lại mà mạng chưa lên, đúng lúc người ta
tới chấm công, và không có RTC thì `ts` của những bản ghi đó vô nghĩa. SNTP là nguồn **hiệu
chỉnh**: mỗi lần đồng bộ được thì ghi giờ trở lại DS3231, và `sys.rtc_ntp_set` ghi đúng thứ RTC
đang giữ — 1 sau một lần NTP ghi được RTC, 0 sau khi header `Date` của `api` ghi đè nó, giữ nguyên
khi lần ghi RTC hỏng (§6.2.1). Một RTC đọc ra năm trước 2020 tính là không có giờ.

`flags` bit2 = **`ts` không đến từ một đồng hồ đã từng được NTP đặt**, tức một trong hai
trường hợp: DS3231 báo mất dao động (cờ `OSF`, pin cạn hoặc chưa bao giờ được đặt), hoặc
`sys.rtc_ntp_set` = 0. RTC còn giờ và đã từng được NTP đặt thì bit2 = 0 kể cả khi phiên này
chưa gặp NTP lần nào — sai số ~2 ppm của DS3231 không đáng kể với một bản ghi chấm công.
Server đọc bit2 để biết `ts` tin được tới đâu và **không** được thay `ts` bằng giờ nhận gói:
giờ vào làm là dữ liệu của thiết bị, không phải của broker.

**Ai làm gì.** `sys_time` (L2) đọc `OSF` với thanh ghi giờ, đặt giờ hệ thống, chạy SNTP và ghi
giờ đã hiệu chỉnh trở lại DS3231; nó **báo nguồn giờ ra ngoài** qua API và **không chạm NVS**,
vì §4.5.4 cấm L2 phụ thuộc L2. Cờ bền `sys.rtc_ntp_set` do **tầng nối dây** đọc lúc boot rồi
đưa vào `sys_time`, và ghi lại khi `sys_time` báo SNTP vừa thành công. `svc_attendance` (L5)
hỏi nguồn giờ để đặt bit2 lúc dựng bản ghi. Cách chia này giữ `sys_time` test được trên host
mà không cần storage, và giữ một nguồn sự thật duy nhất cho câu hỏi giờ có đáng tin hay không.

**`record_count` của header log luôn bằng 0.** Header ghi một lần lúc tạo file, nên con số này
chỉ đúng được nếu ghi lại header sau mỗi bản ghi — thêm một lần ghi cộng một `sync` vào cùng
một block cho mỗi 48 byte, tức gấp đôi giá của §6.2.6 và dồn hết vào một block duy nhất. Người
đọc lấy số bản ghi từ kích thước file: `(size − 32) / 48`. Header vẫn phải có vì `magic` và
`record_size` là thứ bắt được một file lệch định dạng, và `format_ver` là thứ cho phép migrate.

**`log/cursor.bin` — 16 B, một bản ghi duy nhất.** §6.2.3 khai file này, §6.2.7 buộc mọi layout
nhị phân phải có bảng trong §6.2, nên bảng của nó là:

| Offset | Kích thước | Trường |
|---|---|---|
| 0 | 4 | `magic` = `'ACU1'` |
| 4 | 2 | `format_ver` u16 |
| 6 | 2 | `file_index` u16 — đã đồng bộ tới `attend.NNN` nào |
| 8 | 4 | `offset` u32 — byte kế tiếp trong file đó, luôn là 32 + k×48 |
| 12 | 4 | `crc32` |

Con trỏ ghi bằng **đúng đường hai pha của `faces.bin`** (§6.2.6): mất điện giữa lúc ghi để lại
con trỏ cũ nguyên vẹn, không để lại 16 byte nửa vời. Con trỏ cũ chỉ gây gửi lại, đúng ý đồ
at-least-once. Không có `cursor.bin` nghĩa là chưa đồng bộ gì, tức `{0, 32}`.

**`log/boot.bin` — 16 B, một bản ghi duy nhất.** Bản thứ hai của `sys/boot_count`, theo đoạn
`local_id` ở trên:

| Offset | Kích thước | Trường |
|---|---|---|
| 0 | 4 | `magic` = `'BOT1'` |
| 4 | 2 | `format_ver` u16 |
| 6 | 2 | `reserved` |
| 8 | 4 | `boot_count` u32 — nửa cao của mọi `local_id` máy đang sinh |
| 12 | 4 | `crc32` |

Ghi bằng đường hai pha như `cursor.bin`, một lần mỗi lần khởi động và một lần khi server nâng số
đếm, nên không bao giờ thành nhịp ghi đều. File hỏng thì đọc `boot.bin.bak`; cả hai hỏng thì
tính như vắng, tức 0, và hai chỗ còn lại giữ số.

**Ai làm gì.** `sys_storage` (L2) sở hữu tên file, header, xoay vòng 256 KB, `cursor.bin` và
việc xoá file đã đồng bộ hết — §4.1 cho nó độc quyền gọi `lfs_*`, và mục này đã giao cho nó
một hàm header dùng chung cho cả hai định dạng. `svc_attendance` (L5) chỉ đưa xuống bản ghi
48 B đã dựng sẵn. `svc_sync` (L5) đọc bản ghi ở con trỏ, gửi, rồi đẩy con trỏ **sau khi** có
ack. Không component nào ngoài `sys_storage` biết log gồm mấy file.

#### 6.2.6 Quy tắc ghi — chống mất điện

| Việc | Cách ghi | Mất điện giữa chừng thì sao |
|---|---|---|
| Sửa `faces.bin` | Ghi `faces.bin.tmp` → `lfs_file_sync` → rename `faces.bin`→`faces.bin.bak` → rename `faces.bin.tmp`→`faces.bin` | `faces.bin` hoặc còn nguyên bản cũ, hoặc đã là bản mới. Không bao giờ nửa vời. Boot sau đọc `faces.bin`; CRC sai thì rơi về `faces.bin.bak` |
| Thêm bản ghi chấm công | `lfs_file_write` + **`lfs_file_sync` ngay sau mỗi bản ghi**. Lần ghi sau **cắt cái đuôi dở** về mốc 32 + k×48 trước khi ghi tiếp | Bản ghi cuối dở dang bị cắt, các bản ghi trước còn nguyên. Không cắt thì n byte lẻ đó đẩy lệch mọi bản ghi ghi sau nó và cả file đọc ra sai |
| Cập nhật `cursor.bin` | Ghi **SAU KHI** broker trả ack QoS 1, bằng đường hai pha của `faces.bin` | Gửi lại bản ghi đã gửi → server khử trùng bằng `local_id`. Đây là at-least-once, đúng ý đồ — thà trùng còn hơn mất |
| Cập nhật `boot.bin` | Ghi NVS `sys/boot_count` trước, rồi `boot.bin` bằng đường hai pha của `faces.bin` | `boot.bin` còn số cũ, nhỏ hơn đúng một; lần khởi động sau lấy số lớn hơn của hai bản nên vẫn tăng |
| Xoay vòng log | Bản ghi kế tiếp không còn vừa trong 256 KB → mở `attend.NNN+1`, ghi header rồi ghi vào đó. Xoá file cũ chỉ khi `cursor.file_index` đã vượt qua nó | Không mất bản ghi chưa sync. Không file nào vượt 256 KB, nên người đọc chặn được kích thước buffer |
| `tmp/` | Xoá sạch trong `sys_storage_init()` | Không cần quan tâm |

`lfs_file_sync` sau mỗi bản ghi 48 B là đánh đổi có chủ đích: chậm hơn (~10–20 ms/lần ghi) nhưng bản ghi chấm công không được phép mất. Tần suất ghi thấp (vài chục lần/ngày) nên không ảnh hưởng gì.

**Tuổi thọ flash**: 87.000 lần ghi × 48 B, LittleFS có wear-leveling, phân vùng 4 MB → không phải lo trong vòng đời thiết bị. Ngược lại, **không được** ghi `heartbeat` hay log debug xuống LittleFS mỗi giây — đó mới là thứ giết flash.

#### 6.2.7 Struct định nghĩa ở đâu

Mọi layout nhị phân trong §6.2 tồn tại ở **đúng một file**:

```
firmware/components/sys_storage/include/storage_format.h
```

File này là bản dịch 1:1 của §6.2.2, §6.2.4, §6.2.5 sang C — kèm đường dẫn file của §6.2.3 (`STORAGE_FACES_PATH`, …) để không component nào gõ lại chuỗi `/lfs/db/...` — và **bắt buộc có `static_assert`** để trình biên dịch chốt lại con số, không để nó chỉ là bảng trên giấy:

```c
#pragma once
#include <assert.h>
#include <stdint.h>

#define STORAGE_FACES_MAGIC   0x31424446u   // 'FDB1'
#define STORAGE_FACES_VER     3u
#define STORAGE_EMBED_DIM     512

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t employee_id;
    uint16_t template_idx;
    uint8_t  quality;
    uint8_t  flags;
    float    scale;                       // dequant cho embedding int8
    int8_t   embedding[STORAGE_EMBED_DIM];
    int64_t  updated_at_ms;
    char     name[STORAGE_NAME_CAP];      // UTF-8, có \0 cuối
    uint8_t  reserved[4];
    uint32_t crc32;
} storage_face_record_t;

static_assert(sizeof(storage_face_record_t) == 576, "face record must match KEHOACH 6.2.4");
static_assert(offsetof(storage_face_record_t, embedding) == 16, "embedding offset drifted");
```

Ba hệ quả bắt buộc:

- `svc_facedb` và `svc_attendance` **include file này**, không tự khai lại struct.
- Đổi layout thì tăng `format_ver` **và** sửa §6.2 trong cùng một commit — giống luật GPIO ở §2.
- `ml/bench/device_client.py` khi cần đọc dump từ board thì sinh format string từ chính file này, không gõ tay `struct.unpack`.

#### 6.2.8 Partition `assets` (SPIFFS)

```
/assets
└── snd/
    ├── ok.wav                                    # tiếng bíp; 16 kHz, 16-bit, mono như mọi clip ở đây
    ├── vi/{thanks,hello,look_ahead,turn_left,turn_right,saved,added}.wav   # bảy câu nói tiếng Việt
    └── en/{thanks,hello,look_ahead,turn_left,turn_right,saved}.wav   # sáu câu tiếng Anh: không có `added`
```

Không task nào ghi vào nó lúc chạy → dùng SPIFFS là đủ, nhẹ hơn LittleFS. SPIFFS của IDF không có cờ mount read-only: phân vùng mount bình thường, chỉ là không ai ghi. Cập nhật bằng cách dựng lại ảnh rồi ghi đè cả partition qua cổng nạp, `make fw-assets` rồi `make fw-part-write PART=assets IN=firmware/build/assets.bin`; OTA chưa có đường cho gói `ASSETS` (§7.7). Ảnh do `assets/build_assets.py` dựng bằng `spiffsgen.py` của IDF; script giữ **bảng ánh xạ** từ tên file nguồn sang tên trên thiết bị, nên đổi file âm thanh không phải sửa một dòng firmware nào. Script từ chối clip máy không phát được, theo đúng phép thử của `audio_task`: không phải PCM (mã định dạng 1), không phải 16 kHz 16-bit mono, hay to hơn `STORAGE_SOUND_CAP_BYTES` (128 KiB, khoảng 4 s); và từ chối bộ ngôn ngữ nào cộng tiếng bíp mà vượt vùng `STORAGE_SOUND_POOL_BYTES` `audio_task` nạp chúng vào.

**Máy nói khi một việc đã xong, và khi người trước máy phải làm bước kế mà không nhìn được màn.** Một lần từ chối đã hiện chữ và đổi màu khung ngắm ngay trước mặt người đứng đó (§4.5.5h.1), còn phát tiếng cho nó thì **thông báo cái trượt của người ta ra cả phòng** — kiosk đặt ở cửa, người xung quanh nghe được. Ở màn `Capture` thì ngược lại: người đang quay đầu không đọc được kính, nên mỗi bước ở đó được nói ra.

| Lúc | `app_sound_t` | Ai đẩy vào `q_audio` | Phát |
|---|---|---|---|
| Mở cửa sau một lượt chấm công, kể cả lượt chỉ mở cửa | `APP_SOUND_OK` cùng mã nhân viên | `attend_task` | `hello` rồi tên của người ấy (§7.8): "Xin chào …" · "Hello …"; người chưa có clip tên thì `thanks`: "Xin cảm ơn" · "Thank you" |
| Màn `Capture` chờ mẫu chính diện | `APP_SOUND_LOOK_AHEAD` | `ui_task` | `look_ahead`: "Nhìn thẳng vào camera" · "Look at the camera" |
| Chờ mẫu nghiêng trái | `APP_SOUND_TURN_LEFT` | `ui_task` | `turn_left`: "Quay nhẹ sang trái" · "Turn slightly to the left" |
| Chờ mẫu nghiêng phải | `APP_SOUND_TURN_RIGHT` | `ui_task` | `turn_right`: "Quay nhẹ sang phải" · "Turn slightly to the right" |
| Đã lưu đủ ba mẫu | `APP_SOUND_SAVED` cùng mã nhân viên | `ui_task` | `added` rồi tên của người ấy (§7.8): "Đã thêm, …"; chưa có clip tên, hay màn tiếng Anh, thì `saved`: "Đã lưu khuôn mặt" · "Your face has been saved" |

Câu nhắc đi theo câu `Capture` đang hiện: `ui_kiosk_capture_cue()` trả nó, `ui_task` đọc mỗi nhịp và đẩy tiếng khi câu đổi. Một mẫu giữ được thì câu của mẫu kế được đọc ngay, không có tiếng bíp riêng: câu kế đã báo mẫu trước lấy xong, và một tiếng bíp chen trước nó là một âm thanh thứ hai, khác giọng, cho cùng một tin. Mẫu cuối không có câu kế nên lặng cho tới "Đã lưu khuôn mặt", câu chỉ vào hàng sau khi bảng mẫu đã ghi xong xuống flash, chừng thời gian một lần ghi (1,8–2,3 s); trong lúc ấy khung ngắm đã xanh và màn đã hiện "Đã thêm". Mỗi câu nhắc chỉ nói một lần cho mỗi mẫu. Màn này không có câu nhắc quay nhầm bên (§4.5.5h.2).

**Không nói:** "Giữ nguyên" chỉ kéo dài 300 ms, ngắn hơn chính câu nói; "Lại gần hơn" và "Lùi lại một chút" ở màn quét bật lên với mọi người đi ngang; từ chối, ảnh giả, không nhận ra là cái trượt của người ta; lỗi ở màn `Capture` hiện chữ trước mặt người vận hành. `APP_SOUND_DENIED` và `APP_SOUND_SPOOF` vì thế không ai đẩy, và còn trong bảng để không phá hợp đồng của `app_events.h`. `APP_SOUND_ENROLL` cũng không ai đẩy: khe của nó giữ tiếng bíp để phát thay khi thiếu `thanks`.

**Câu nói theo ngôn ngữ của kiosk.** `audio_task` hỏi `ui_kiosk_language()` trước mỗi lần phát — mã ngôn ngữ màn đang nói, giữ trong RAM nên một lần mở cửa không phải chờ khoá NVS; khác bộ đang nạp thì nạp lại bộ `snd/<ngôn ngữ>/` rồi mới phát. Một vùng PSRAM `STORAGE_SOUND_POOL_BYTES` (320 KiB) cấp **một lần lúc lên** giữ `ok.wav` và các câu của ngôn ngữ đang chọn; đổi ngôn ngữ là đọc đè lên chính vùng ấy, không cấp phát gì thêm. Kể cả tiếng bíp, bộ tiếng Việt chiếm 189.428 B và bộ tiếng Anh 210.868 B của 327.680 B; `build_assets.py` từ chối bộ nào vượt. Câu nào thiếu thì im, riêng `thanks` thiếu thì phát tiếng bíp: kiosk đã ghi `assets` từ trước khi có các câu này vẫn kêu lúc mở cửa, vì OTA chưa có đường cho gói `ASSETS` (§7.7).

**`ok.wav` là tiếng bíp sinh bằng code, không phải bản ghi.** `assets/sounds/gen_beep.py` viết `sounds/beep.wav`: một sin 2 kHz dài 150 ms, hai sườn cosin 5 ms để loa không lách cách lúc bật tắt, đỉnh nửa thang (−6 dBFS). Nửa thang cân hai đầu: `drv_audio` chỉ nhân xuống theo âm lượng nên file nhỏ thì thanh trượt không nâng lên được, còn ở 100 % âm lượng dòng amp vẫn dưới ngân sách rail 1 (§2.5). Đổi cao độ, độ dài hay độ to là sửa hằng số trong script, sinh lại file rồi dựng lại ảnh như trên.

**Câu nói do TTS đọc, không phải bản ghi, và cả máy nói bằng một giọng.** `voice/gen_voice.py` đọc bảy câu tiếng Việt và sáu câu tiếng Anh bằng KhanhTTS-OmniVoice (`kjanh/KhanhTTS-OmniVoice@20d056b8`, Apache 2.0, học tiếng Việt và tiếng Anh). Chỉ "Xin cảm ơn" tiếng Việt dùng giọng thiết kế `female, young adult, moderate pitch`; mười hai câu còn lại, kể cả bộ tiếng Anh, **nhân bản giọng của chính bản ấy** (bản ấy cùng chữ của nó làm mẫu tham chiếu của OmniVoice). Giọng thiết kế bốc một người mới mỗi lần sinh, nên thiết kế riêng từng câu là mỗi câu một người: ECAPA-TDNN (SpeechBrain, VoxCeleb) chấm độ giống giọng của những câu như thế với câu cảm ơn chỉ −0,07…0,20, còn các câu nhân bản đang dùng được 0,35…0,51. Nhân bản từ mẫu tiếng Việt thì tiếng Anh mang giọng Việt; đó là giá của một giọng cho cả máy.

**Mỗi câu có độ dài đặt tay, và chỉ giữ bản nghe ra đúng từng chữ.** Để OmniVoice tự ước, bộ ước của nó nới câu ngắn ra (dưới ngưỡng thì nâng theo luỹ thừa 1/3), và model lấp phần thời gian thừa bằng cách đọc to chính chuỗi mô tả giọng hoặc nói lại câu: PhoWhisper nghe "xin cảm ơn female young adults", "nhìn thẳng vào camera nhìn thẳng vào camera", và bản "Thank you" chỉ còn "young adult". Nên `TAKES` trong script đặt cho từng câu một độ dài và một seed, chọn trong 16 bản ứng viên của câu ấy (bốn độ dài quanh 0,28 s mỗi âm tiết cộng 0,15 s, bốn seed): bản giữ lại phải được PhoWhisper-large nghe ra khớp từng chữ ở cả bản 24 kHz lẫn bản 16 kHz nạp vào máy, vì phép đổi tần số đủ lật "đã" thành "lã" hay "slightly" thành "slight"; trong số đó lấy các bản giống giọng câu cảm ơn nhất, cách nhau không quá 0,05, rồi bản ngắn nhất cho nhịp nói tự nhiên. Tiếng Anh đổi hai câu cho khỏi bị nuốt âm: "Turn slightly to the left/right" thay "Turn slightly left/right" (nghe ra "slight left" ở cả 18 bản) và "Your face has been saved" thay "Face saved" và "Your face is saved" (giọng nhân bản đọc ra "face save" ở 28 và "your face is safe" ở 27 trên 36 bản). Chữ trên màn giữ nguyên. Hai bản `hello` ("Xin chào,", "Hello,") chọn theo đúng luật ấy nhưng người nghe lại là Zipformer 30M của §7.8, có "hello" trong vốn từ dù học tiếng Việt; dấu phẩy giữ giọng ngân để tên nối tiếp như cùng một câu (`docs/measurements/voice.md` §6). `added` ("Đã thêm,") chỉ có tiếng Việt: Zipformer không nghe ra "Added", nên màn tiếng Anh nói `saved` như cũ (§7 của sổ đo).

Mỗi câu được đổi từ 24 kHz xuống 16 kHz, cắt lặng chừa 30 ms đầu và 120 ms đuôi cho âm tiết cuối tắt hẳn, vuốt hai đầu 5 ms và đưa đỉnh về nửa thang như tiếng bíp. Mỗi câu dài 0,48–1,36 s, `hello` ngắn nhất. Sinh lại bằng `make fw-voices`, chạy trong image của khối `voice/` (§7.8). Hai lần chạy trên cùng máy ra cùng từng byte; GPU hay driver khác thì không bảo đảm điều đó, nên file đã commit mới là nguồn, và đổi câu nào thì nghe lại câu ấy.

Font không nằm ở đây: bốn bảng chữ 4bpp của kiosk biên dịch thẳng vào ảnh firmware (`assets/fonts/kiosk_ui_{15,20,24,28}.c`, §4.5.5h), vì chúng phải vẽ được trước khi mount xong bất cứ thứ gì.

### 6.3 Bảng dữ liệu — nằm ở đâu và vì sao

| Dữ liệu | Kích thước | Vùng | Cách cấp phát | Vì sao |
|---|---|---|---|---|
| Camera FB ×4 (480×320 RGB565) | 4 × 300 KB = 1.200 KB | **PSRAM** | `fb_location = CAMERA_FB_IN_PSRAM`, `fb_count = 4`, `grab_mode = CAMERA_GRAB_LATEST` | Quá lớn cho SRAM. Một cấu hình cho cả preview và AI (§2.1), nên không có buffer riêng cho nhánh AI. **Cần 4 chứ không phải 3**: `ai_task` giữ một khung tới 2 giây và `cam_task` giữ một khung suốt lúc vẽ, nên với 3 khung cảm biến không còn chỗ để lấp khung kế tiếp và chu kỳ thành *lấp + xử lý* thay vì `max(lấp, xử lý)` — đo 11/09: preview **8,1 fps** với 3 khung, **14,18 fps** với 4, cùng phòng cùng bản (`docs/measurements/latency.md` §6) |
| LCD bounce buffer (2 × 20 dòng) | 2 × 12.800 B = **25.600 B** | **SRAM (DMA)** | `MALLOC_CAP_DMA \| MALLOC_CAP_INTERNAL` | SPI DMA đọc trực tiếp từ PSRAM bị giới hạn → bắt buộc bounce qua RAM nội. Hai đệm chứ không một: nạp lại cái đang chờ truyền là thứ vẽ ra sọc dọc (E7-T5). **20 dòng chốt 23/09** để trả RAM nội cho ESP-DL, trên bảng đo 19/09 — xem luật ngay dưới §6.4 |
| **`arena_fast`** (TFLM) — detect một mình @160×120 | **189.628 B** đo thật | **PSRAM** | `heap_caps_aligned_alloc(16, n, MALLOC_CAP_SPIRAM)` | Không nhánh nào nằm vừa SRAM nội (§6.4); `ai_engine` cấp theo `arena_hint` rồi làm tròn lên bội KB |
| **`arena_big`** (TFLM) — anti-spoof @80×80 và recognition @113×113 **chung một `MicroAllocator`** | **748.524 B** đo thật 18/09 (V1SE nhập); 422.764 B với student width 32 | **PSRAM** | như trên | `Σ tail + max(head)` theo §3.8, không phải tổng hai arena. Bản hai backbone từng chiếm 823.148 B |
| Trọng số 3 model | TFLM `.tflite` ≈ 1.480 KB (158 + 602 + 720, đo thật) · ESP-DL `.espdl` ≈ 2.160 KB (224 + 551 + 1.386) | TFLM: **flash mmap**. ESP-DL: **PSRAM**, chép từ mmap lúc nạp cho nhánh bật `AI_WEIGHTS_PSRAM_*` (mặc định cả ba) | `esp_partition_mmap`; ESP-DL cấp bản chép bằng chính bộ nạp của nó (`param_copy`) | Mmap không tốn RAM và chỉ đọc. Bản chép đổi PSRAM lấy đường octal 8 bit thay cho flash QIO 4 bit — đo 23/09 nhanh hơn 3–25% tuỳ model — nhưng một phép ghi lố heap sẽ âm thầm sửa trọng số thay vì crash tại chỗ |
| Ảnh crop recog / spoof (tensor đầu vào) | 113×113×3 hoặc 112×112×3 · 80×80×3 int8 | **PSRAM** | nằm trong arena TFLM hoặc bộ nhớ của `dl::Model` | Hậu xử lý ghi thẳng vào tensor đầu vào của graph, không qua buffer trung gian |
| **Bộ nhớ riêng của ESP-DL** — tensor, module, tên | **3.281 KB** với trọng số đã chép, đo 23/09 trên bộ deploy (349 + 792 + 2.140 KB; `measurements/latency.md` §13.6) | **PSRAM**; object nhỏ dựng trong guard `heap_caps_malloc_extmem_enable(0)` | `dl::Model`, `max_internal_size = 0` | Thay chỗ hai arena TFLM (917 KB đo cùng bench). Để trong RAM nội thì mỗi model ăn 25–41 KB (§6.4) |
| Bảng embedding (1.000 bản ghi × 576 B, int8 + scale) | **576 KB** | **PSRAM** (cache) + `storage` (bản gốc) | `MALLOC_CAP_SPIRAM` | Cosine search quét toàn bảng → phải ở RAM |
| Log chấm công offline | tới 4 MB | **Flash LittleFS** | append-only | Chịu được mất điện |
| Device JWT và các khoá của `device` | ~4 KB | **NVS**, chưa mã hoá tới khi xong E13-T3 | `nvs_flash` | CA của broker nhúng trong firmware (§7.3) |
| Cover map của `ui_kiosk` | 2 × 320×480 = 307.200 B: hai ô luân phiên, một ô trên kính và một ô đang vẽ | **PSRAM** | `heap_caps_malloc` | 1 byte mỗi pixel: 4 bit chỉ số bảng màu (0 để lọt video) + 4 bit độ phủ (§4.5.5h) |
| Câu nói ghép "Xin chào" + tên | `STORAGE_VOICE_SENTENCE_BYTES` = 196.608 B | **PSRAM** | `heap_caps_malloc(…, MALLOC_CAP_SPIRAM)` một lần khi `audio_task` lên | Clip tên đọc từ LittleFS mỗi lượt mở cửa, ghép với `hello` rồi phát trong một lần bật amp (§7.8) |
| Wi-Fi + lwIP buffer | ~55 KB | **SRAM (bắt buộc)** | IDF tự quản | Không thể để PSRAM |
| Stack 10 task | ~53 KB | **SRAM (bắt buộc)** | FreeRTOS | |

### 6.4 Ngân sách SRAM 512 KB

| Mục | Ước tính |
|---|---|
| `.data` + `.bss` firmware (ESP-DL, driver) | ~70 KB |
| Wi-Fi + lwIP (BT tắt) | ~55 KB |
| Stack 10 task | ~53 KB |
| LCD bounce + DMA descriptor | **~27 KB** |
| Buffer ảnh crop (spoof + recog) | ~57 KB |
| Heap dự phòng (malloc lặt vặt, TLS handshake ~30 KB) | ~60 KB |
| **Còn lại cho arena** | **≈ 175 KB** |

**Đệm bounce là khoản lớn thứ hai của RAM nội, và là đòn bẩy duy nhất của nó.** `drv_lcd` cấp hai
đệm `BOUNCE_ROWS` × 320 px × 2 B: 48 dòng là 61.440 B (1/10 khung, lựa chọn tròn ở E7-T5 không kèm
số đo), 32 dòng là 40.960 B, **20 dòng là 25.600 B**. Mỗi bậc đổi RAM lấy số lượt DMA mỗi khung:
10, 15, rồi 24.

Ràng buộc phải giữ khi đụng vào là điều kiện của §2.3A: **`T_w < 2·T_s`**. Panel chạy **24 Hz**
(`drv_lcd` ghi `0xB1`) nên `T_s` = 41,7 ms và trần là **83,4 ms** — tia quét chạy trước con trỏ
ghi suốt vòng đầu và chỉ đuổi kịp ở vòng sau, nên phép ghi được phép dài hơn một khung, chỉ
không được dài hơn hai.

Quét 19/09, mỗi mức 5 mẫu preview, `T_w` đo từ sau khoá pha tới strip cuối:

| Dòng | Strip mỗi khung | `T_w` median | `T_w` max | Biên tới 83,4 ms | fps | Hai đệm |
|---|---|---|---|---|---|---|
| 48 | 10 | 37,8 ms | 42,5 ms | 40,9 ms | 11,58–13,61 | 61.440 B |
| **32** | 15 | **38,9 ms** | 41,6 ms | 41,8 ms | 12,30–13,48 | **40.960 B** |
| 20 | 24 | 44,2 ms | 49,2 ms | 34,2 ms | 11,47–12,98 | 25.600 B |

**Cả ba đều thừa biên, và mắt không thấy khấc ở mức nào** — chủ repo nhìn kính từng mức. 19/09
chốt **32**: thu về 20.480 B với giá 1,1 ms, còn 20 dòng đòi thêm 6,4 ms để lấy thêm 15 KB. 6,4 ms
ấy không miễn phí dù không xé: nó là thời gian CPU của `cam_task` trên **core 0**, nơi §5.2 đã ghi
là core đông.

**Từ 23/09 chốt 20 dòng, vì ESP-DL cần đúng khoản đó.** Đo `bench_mem` trên kiosk thật, cùng
board, cùng lúc Wi-Fi lên: đáy RAM nội **36.803 B** với TFLM, **22.787 B** với ESP-DL — thư viện
esp-dl chiếm tĩnh 13,7 KB (§6.4 dưới, kernel tie728 nằm IRAM), trượt cổng 24 KB của E9-T31. 20
dòng đo được trả lại 15.280 B: đáy ESP-DL **38.067 B**, ngang TFLM 32 dòng (`measurements/ram.md`
§10), với cái giá đã đo sẵn ở bảng trên: +6,4 ms CPU core 0 mỗi khung và biên `T_w` còn 34,2 ms
tới trần. Chủ repo chọn đổi ấy thay vì hạ cổng hay giữ TFLM; E9-T31 đo lại fps và khấc ở 20 dòng
trên kiosk ESP-DL.

🔬 **Bảng này so ba mức được, nhưng không so chính xác được.** `T_w` đo bằng đồng hồ tường nên
nó gồm cả lúc `cam_task` bị chiếm chỗ trên core 0, và phép quét không khoá tải AI lẫn ánh sáng.
Bằng chứng: chính bản 32 dòng ấy, đo lại lúc có mặt người và gain 64/16, cho `T_w` **43,7–51,2 ms**
thay vì 37,3–41,6 ms của lượt quét, và fps 11,0–11,5 thay vì 12,3–13,5. Chênh lệch giữa ba mức
nhỏ hơn chênh lệch do tải gây ra, nên **thứ bảng này chốt được là "cả ba đều dưới trần 83,4 ms",
không phải "mức nào nhanh hơn mức nào bao nhiêu"**. fps thì trần camera 14,19 đã chặn trước rồi.

Muốn con số sạch thì phải đo trong `test_apps` không có AI và ánh sáng cố định — chưa cần, vì
quyết định chỉ dựa vào trần.

**Hệ quả, sau khi E8-T7 đo thật** (`docs/measurements/arena.md`):

| Arena | Dùng | Cấp | Ở đâu | So với bảng trên |
|---|---|---|---|---|
| `arena_fast` — detect một mình | 189.628 B | 224 KB | SRAM nội | vượt **49 KB** |
| `arena_big` — spoof + recog chung | 748.524 B | 466 KB | PSRAM | bảng này không tính, vì chỉ tính SRAM |

Nạp cả ba trong `bench_ai` xong, RAM nội còn **111 KB**. Nhưng `bench_ai` chưa có Wi-Fi,
LVGL, camera lẫn LCD, nên năm dòng dưới của bảng vẫn chưa chi đồng nào: 55 + 53 + 42 + 57 +
60 = **267 KB**. 111 KB không trả nổi 267 KB, tức **giữ `arena_fast` ở SRAM nội là không
đủ chỗ cho phần còn lại của hệ**.

**Đã chốt: `AI_ARENA_FAST_INTERNAL=n`, cả hai arena ở PSRAM** — và đo lại trên board xác
nhận:

| | `arena_fast` ở SRAM nội | `arena_fast` ở PSRAM |
|---|---|---|
| RAM nội trống sau khi nạp cả ba | 111 KB | **331 KB** |
| Cân đối với 267 KB còn nợ | −156 KB | **+64 KB** |
| detect | 209,1 ms | **232,5 ms** (+23,4) |

Trả 224 KB lại cho hệ thu về **220 KB RAM nội đo thật**, giá là **+23,4 ms mỗi frame** trên
detect, tức 2,0% của một lượt 1.159 ms. Trong 267 KB kia có bounce buffer LCD (40.960 B lúc đo, 25.600 B từ 23/09) bắt
buộc là DMA nội, nên không có cách nào giữ `arena_fast` ở SRAM mà vẫn đủ chỗ cho LCD.

Đường quay lại khi model nhỏ đi: **thu nhỏ model trước, bật `AI_ARENA_FAST_INTERNAL=y` sau**.
`arena_big` đã nhỏ đi hai lần và cả hai đều là số đo: hạ `width` của recognition xuống 32
đưa 823.148 B về 476.188 B, bỏ nhánh ngữ cảnh của anti-spoof đưa tiếp về 422.764 B; rồi lên lại
**748.524 B** khi V1SE nhập thay student (ADR-0004), vì đầu spoof 675 KB lớn hơn đầu recog 412 KB.
`arena_fast` chỉ nhỏ đi khi chính detect nhỏ đi.

Bảng trên là ngân sách **tổng**, mà thứ chặn `arena_fast` lại là dải liền mạch (§3.8).

**E8-T9 đã đo, 13/09** (`docs/measurements/arena.md` §9), kiosk chạy thật với ngoại vi cắm đủ:

| Mốc | RAM nội trống | PSRAM trống |
|---|---|---|
| trước `app_boot` | 249 KB | 8.189 KB |
| sau `app_boot` (ba model đã nạp) | 95 KB | 5.844 KB |
| kiosk chạy, đáy qua 6 mẫu | **71 KB** | 5.844 KB |

Hệ chi **260 KB** cho năm dòng chưa tính, sát con số ước 267 KB. Đáy đứng yên qua cả sáu mẫu
nên không có chỗ nào rò. Hai khoản **chưa** trả đồng nào: LVGL chưa tồn tại, và lượt đo ấy
Wi-Fi không vào được mạng nên chưa có phiên TCP lẫn 30 KB bắt tay TLS.

Con số phải mang sang E10-T1 không phải 71 KB mà là **mảnh liền mạch lớn nhất: 32 KB**. Một đệm
vẽ xin quá mức đó ở RAM nội sẽ trượt dù tổng còn trống, đúng cơ chế đã hạ `arena_fast` xuống
PSRAM; cover map của `ui_kiosk` vì thế nằm ở PSRAM, nơi còn 5,8 MB.

**Đo lại 18/09 khi hai khoản kia đã trả** (`arena.md` §13): giao diện tám màn hình, `audio_task`
và một phiên Wi-Fi vào mạng thật đều đã lên.

| Mốc | 13/09 | **18/09** |
|---|---|---|
| đáy RAM nội, kiosk chạy | 71 KB | **40 KB** |
| mảnh liền mạch lớn nhất | 32 KB | **31 KB** |
| đáy PSRAM | 5.844 KB | 5.070 KB |

Đáy vẫn phẳng qua sáu mẫu nên không có chỗ rò; hệ chỉ đơn giản đã chi thêm 31 KB cho những thứ
mới. **Bảng chi tiết từng thành phần — tĩnh theo component, ngăn xếp từng task, các khối DMA
lớn, và sổ PSRAM khép được tới 0,24 % — nằm ở `docs/measurements/ram.md`.** Hai điều bảng ước tính ở đầu §6.4 không nói ra mà số
đo nói: **đệm bounce của LCD 61.440 B cộng đệm DMA của camera 30.720 B là 92 KB, hơn một nửa
heap lúc boot, và không có đường nào đẩy sang PSRAM**; còn heap nội **không phải một khối** —
heap chính 244 KB đã đầy (mảnh lớn nhất 4 KB, đáy 1.708 B), toàn bộ 31 KB liền mạch nằm ở một
vùng riêng chưa ai từng xin. Nên "còn 40 KB" không có nghĩa là xin được một khối 40 KB.

**Đồng bộ lại không rơi lệnh có giá bằng PSRAM, không bằng RAM nội** (E10-T23): hàng đợi roster
603 KB, bộ ghép tin MQTT bị chia mảnh 4 KB và danh sách chờ 2,3 KB đều nằm ở PSRAM, tức khoảng
610 KB lấy từ đáy 5.070 KB; RAM nội lại nhẹ đi khoảng 3,7 KB vì hàng đợi bốn chỗ cũ nằm ở heap
nội. Đáy PSRAM đo 09/10, có phiên TLS, là 2.046 KB: thấp hơn ngày 23/09 649 KB (`measurements/ram.md` §11).
Bộ model khoá 14/10 có nhánh anti-spoof `int16_top1` dựng ra 1.138 KB PSRAM, hơn bản trước 326 KB.
Vì vậy kiosk đo ngày 22/10 chỉ còn 1.788 KB PSRAM trống lúc chạy, dưới mốc 2.000 KB của E9-T31
(`measurements/ram.md` §13).

**Khoản duy nhất của bảng trên còn chưa trả là bắt tay TLS**, và đó là chỗ chật: mặc định
mbedTLS của IDF là đệm vào 16 KB cộng đệm ra 4 KB **mỗi phiên**, trong đó đệm vào phải là một
dải liền 16 KB lấy từ đúng mảnh 31 KB; cộng ngăn xếp `mqtt_task` 6 KB và `sync_task` 5 KB của
§5.2, 40 KB tiêu gần hết trước khi phân tích chuỗi chứng thư. **Đã chốt 18/09: `MBEDTLS_EXTERNAL_MEM_ALLOC=y`**, khai ở
`sdkconfig.defaults.esp32s3` vì đây là quyết định của board chứ không của một profile. Chọn nó
thay vì hạ `MBEDTLS_SSL_IN_CONTENT_LEN` hay bật đệm động vì cả hai cách kia **vẫn giữ TLS trong
RAM nội** — chỉ giảm bớt phần ăn — trong khi cách này đưa hẳn sang nơi còn 5 MB và trả lại
nguyên vẹn lưới an toàn 32 KB của DMA. Hạ ngưỡng còn thêm một rủi ro không đáng: bản tin bắt tay
lớn hơn đệm là **hỏng tay bắt**, mà kích thước chuỗi chứng thư thì do broker quyết. Cái giá là
bắt tay chạy trên PSRAM nên chậm hơn: đo 09/10, từ lúc quay số tới lúc broker trả lời mất 1,2 s, chưa
có số bắt tay trong RAM nội để so — mà bắt tay chỉ xảy ra lúc nối lại, không phải mỗi bản ghi. Nghiệm trên board sau khi gạt: Wi-Fi vẫn nối được và SNTP vẫn chỉnh được giờ.

**ESP-DL đè thêm lên đúng chỗ chật ấy, và phải trả lại bằng PSRAM.** Đo trên file map của ảnh
kiosk: thư viện chiếm tĩnh **10,8 KB IRAM + 4,5 KB `.bss`**; trừ phần tĩnh TFLM không còn link, DIRAM
tĩnh của cả ảnh đi từ **180.392 B lên 194.276 B**, tức **13,6 KB** rời khỏi đáy 40 KB trước khi nạp
model nào. App trial còn đo mỗi `dl::Model` ăn **25–41 KB RAM nội**: tensor đã ở PSRAM
(`max_internal_size = 0`), phần còn lại là vô số `malloc` nhỏ — module, vector, tên tensor — mà
`SPIRAM_MALLOC_ALWAYSINTERNAL` 16 KB đẩy vào RAM nội trước. Ba model cộng lại ~100 KB, tức vượt
cả đáy. Nên `EspdlModel` dựng model trong một guard RAII gọi `heap_caps_malloc_extmem_enable(0)`:
mọi `malloc` trong lúc dựng đi PSRAM trước, và guard trả ngưỡng cũ khi ra khỏi phạm vi. Dựng
trong `ai_engine_init()`, trước khi task nào chạy, nên không `malloc` của ai khác lọt vào khoảng
ấy. Không hạ `SPIRAM_MALLOC_ALWAYSINTERNAL` toàn cục, vì làm vậy là đẩy luôn `malloc` nhỏ của
lwIP và các driver sang PSRAM.

Cổng của E9-T31: kiosk ESP-DL chạy 10 phút có Wi-Fi + MQTT/TLS phải giữ **đáy RAM nội ≥ 24 KB**
và không một dòng `alloc failed`. Guard không đỡ được `malloc(MALLOC_CAP_INTERNAL)` tường minh
nếu ESP-DL tự gọi lúc `run()`; đáy đo được trên kiosk là thứ phủ quyết. `bench_mem` với Wi-Fi,
chưa có phiên TLS, giữ 38.067 B; có phiên TLS thật (09/10) giữ 29.755 B qua 1,5 phút
(`measurements/ram.md` §11). Kiosk chạy đủ giao diện, profile `bench`, giữ 28.675 B qua 16 phút
(22/10, `measurements/ram.md` §13), nên cổng RAM nội đã qua. Trượt cổng thì revert cả lock contract lẫn
mặc định `AI_RUNTIME`.

**Bản `fleet` trên kiosk thật mới là con số sát cổng nhất** (đo 10/10, `measurements/ram.md` §12).
Lượt đo ấy dựng theo `dev` nên còn console, và REPL của nó xin 8 KB ngăn xếp nội; bản phát hành dựng
theo `prod` (§7.7), không có console, nên số ấy là cận dưới. Lúc đã chạy, vùng heap chính 204 KB còn
152 B, mọi chỗ trống còn lại nằm ở vùng dự trữ 32 KB: tổng 8,4 KB, khối liền lớn nhất 4,3 KB, đáy
3,8 KB — dưới cổng 24 KB. Hai luật đi ra từ lượt đo ấy. Bộ đệm chỉ một task dùng
và dùng thưa — bản báo mẫu đăng ký, danh sách mạng đã lưu, bản ghi quét Wi-Fi — cấp ở PSRAM lúc
khởi động, không nằm `.bss` nội. Còn hai đối tượng `Canvas` (7,7 KB biên dòng; bản đồ phủ của chúng
vốn đã ở PSRAM) ở lại RAM nội: dời chúng sang PSRAM đo được preview tụt từ 12,2–12,7 xuống
10,6–11,1 fps.

---

## 7. Backend, Frontend, Deploy

### 7.1 Luồng dữ liệu tổng thể

```
┌──────────────────────── KIOSK (ESP32-S3) ─────────────────────────┐
│ VL53L1X ─wake─► OV5640 ─► [quality gate] ─► YuNet INT8 (160×120)  │
│                                    │  box + 5 landmark            │
│                                    ▼                              │
│                 crop vuông 2,7× quanh hộp mặt, cắt từ khung gốc   │
│                                    ▼                              │
│                        MiniFASNetV1SE INT8 (80×80)                │
│                            live? ──No──► LCD "Giả mạo" + log      │
│                                    ▼ Yes                          │
│                     affine align 112×112 theo 5 landmark          │
│                                    ▼                              │
│                    MobileFaceNet-ECA INT8 → embedding 512-D       │
│                                    ▼                              │
│                     cosine vs face_db  →  id + score              │
│                                    ▼                              │
│              attendance state machine (chống trùng N phút)        │
│                    ├─► LCD kết quả  ├─► loa ├─► IDoor: servo      │
│                    └─► LittleFS (append) ──► q_uplink             │
└───────────────────────────────┬───────────────────────────────────┘
                                │ MQTTS 8883 (QoS1, LWT)
                                ▼
┌──────────────── VPS — Docker Compose ────────────────┐
│ traefik ─┬─► NestJS API ─┬─► PostgreSQL              │
│          │               ├─► Redis + BullMQ          │
│          │               └─► MinIO (clip đọc tên)    │
│          └─► EMQX (MQTTS, auth hỏi API, ACL file)    │
└──────────────────────┬───────────────────────────────┘
                       │ HTTPS + WebSocket
                       ▼
              Next.js trên Vercel (dashboard)
```

### 7.2 Bảo mật — checklist

| Hạng mục | Cách làm |
|---|---|
| Kiosk ↔ broker | MQTTS 8883, cert CA nhúng trong firmware; username là `deviceId`, password là JWT riêng của máy; EMQX hỏi `api` qua HTTP để chấm auth, ACL file chỉ cho máy ghi `kiosk/{chính nó}/up/#` và đọc `kiosk/{chính nó}/down/#` (§7.4) |
| Device token | JWT 90 ngày lưu NVS, **chưa mã hoá** tới khi xong E13-T3; kiosk tự đổi qua `POST /devices/me/token` khi còn 7 ngày, vé cũ sống tới khi vé mới được dùng (§7.3 bước 5) |
| Web ↔ API | Access JWT 15 phút (memory) + refresh httpOnly cookie 7 ngày, có bảng revoke. Đăng xuất một máy cắt luôn vé access và ổ cắm realtime của đúng phiên ấy, không chờ vé hết hạn (§9.23). Lượt gia hạn không mang cookie refresh nhận `204` không thân chứ không phải `401`: chưa đăng nhập là trạng thái thường của người mới mở trang, không phải lỗi, nên console của họ sạch; cookie có mà sai, hết hạn hay đã thu hồi thì vẫn `401`. Mọi vé ký bằng HS256 và mọi chỗ kiểm vé chỉ nhận HS256, ghim ở `JWT_ALGORITHM` |
| Mật khẩu | scrypt N=2^14, r=8, p=5: 16 MiB mỗi lần băm, mức OWASP xếp ngang N=2^17, p=1 mà không đòi 128 MiB RAM cho mỗi lượt đăng nhập đang chạy. Tham số ghi ngay trong chuỗi băm, nên băm cũ vẫn kiểm được và được băm lại ở lần đăng nhập đúng kế tiếp. Đặt hay đổi mật khẩu gửi thư báo cho chủ tài khoản (§9.4) |
| Xác minh hai bước | Vai thuộc `MFA_ROLES` (mặc định `ADMIN`, `HR`, `PAYROLL`) đưa thêm mã TOTP sáu số sau mật khẩu, và chưa qua bước ấy thì không có vé nào. Khoá bí mật mã hoá AES-256-GCM dưới `MFA_KEY`; một mã không dùng lại được; mười mã dự phòng, mỗi mã một lần; sai năm lần thì bước mã khoá 15 phút và chủ tài khoản nhận thư; `ADMIN` đặt lại cho người khác, có audit (§9.4). `MFA_ROLES` khác rỗng mà thiếu `MFA_KEY` thì `api` không khởi động |
| Tài liệu API (Swagger) | `API_DOCS` chọn ai đọc `/docs` và JSON của nó ở `/docs/json`: `open` cho mọi người, mặc định ngoài production; `admin`, mặc định ở production; `off` tắt hẳn. Ở `admin`, ai không có phiên tài liệu nhận **404 `ROUTE_NOT_FOUND`** như một đường không tồn tại, cho cả trang lẫn JSON: tài liệu công khai là bản đồ dâng sẵn cho kẻ dò (OWASP API9). ADMIN bấm *Mở tài liệu API* ở trang Cài đặt: `POST /auth/docs-pass` (ghi audit) cấp một vé ngẫu nhiên dùng **một lần**, sống 60 giây; tab mới mở `/docs?pass=…`, vé đổi lấy cookie `HttpOnly`, `Secure`, `SameSite=Strict`, `Path=/docs`, sống 15 phút, rồi chuyển về `/docs` cho vé rời khỏi thanh địa chỉ. Mỗi request kiểm lại tài khoản còn mở, vẫn là ADMIN và chưa bị cắt phiên. Production tắt *Try it out* (`supportedSubmitMethods: []`): tài liệu ở đó chỉ để đọc, gọi thử thì làm ở máy dev. Mỗi thao tác mở đầu bằng vai được gọi, đọc từ chính metadata `RolesGuard` dùng |
| Dashboard EMQX | Cổng `18083` **không map ra ngoài**; muốn xem thì qua traefik có xác thực, và đổi mật khẩu mặc định `admin/public` ngay lần chạy đầu. `api` gọi REST của nó trong mạng compose để đá phiên máy bị thu hồi (§7.4) |
| Flash | Bật **Flash Encryption** + **Secure Boot v2** ở bản production |
| OTA | Verify sha256; chỉ tải từ đúng gốc API của máy (§7.7); chữ ký bản kê khai đi cùng Secure Boot (E13-T3); rollback tự động nếu boot lỗi (`esp_ota_mark_app_valid_cancel_rollback`) |
| Dữ liệu sinh trắc | Chỉ lưu **embedding**, không lưu ảnh gốc trên kiosk. Kiosk chưa gửi ảnh chấm công, nên server không lưu ảnh nào |
| Rate limit | Ba lớp, đoạn *Chống spam* dưới bảng. Traefik chặn lũ theo IP trước Node; `api` có một hạn mức chung cho **mọi** route theo tài khoản, hạn mức chặt hơn cho việc nặng và cho ô tìm, và hạn mức riêng cho cửa nhận mật khẩu, quên mật khẩu, đăng ký kiosk, đếm ở Redis; sai mật khẩu nhiều lần thì khoá chính tài khoản ấy bất kể IP, và khoá IP đã sai quá nhiều lần |
| Server tự tải URL | Endpoint web-push là URL người dùng đưa, nên đó là đường SSRF. Bản phát hành **không** đến bằng URL: file đi bằng thân request từ bên có token (§7.7), nên đường ấy không còn. Endpoint web-push chỉ nhận host của các dịch vụ push đã biết (FCM, Mozilla, Apple, Windows), và một endpoint đã thuộc tài khoản khác thì không đổi chủ |
| File xuất cho Excel | Ô bắt đầu bằng `=`, `+`, `-`, `@`, tab hay CR là chữ, không phải công thức: `.csv` thêm `'` đằng trước, `.xlsx` ghi mọi ô thành ô chuỗi. Thiếu nó thì một số điện thoại nhân viên tự khai thành công thức chạy trên máy HR |
| File nhập từ Excel | `.xlsx` là file nén: server giải nén thật từng phần dưới một trần cỡ và đếm dòng **trước** khi trao cho bộ đọc, vì cỡ ghi trong file là thứ người gửi tự khai (§9.20 luật 1). Thiếu nó thì một file 16 MB bung ra vài GB trong bộ nhớ `api` |
| Bộ nhớ đệm trình duyệt | API trả `Cache-Control: no-store`. Service worker giữ lần đọc gần nhất **theo từng tài khoản** và xoá sạch khi đăng xuất (§4.7), nên máy dùng chung không đưa dữ liệu của người trước cho người sau. Ngăn ấy **chỉ giữ phản hồi JSON**, thứ trang đọc, nên **không bao giờ giữ file tải về**: file danh bạ hay file ngân hàng nằm lại trên laptop là thứ không ai cần xem lại khi mất mạng. Nó xét theo `Content-Type` chứ không theo `Content-Disposition`, vì một phản hồi khác origin chỉ cho service worker thấy vài header đã được CORS cho phép, và `Content-Type` nằm trong số đó. Khung trang được cất theo đường dẫn **bỏ query**, nên vé đặt mật khẩu trong URL không vào Cache Storage, và trang đọc xong vé thì xoá nó khỏi thanh địa chỉ |
| Trang web trong khung, cookie | Dashboard trả CSP với `frame-ancestors 'none'` (cùng `X-Frame-Options: DENY`), `object-src 'none'`, `base-uri 'self'`, `form-action 'self'` và `connect-src` chỉ tới chính nó cùng `api`: trang lạ không nhúng được dashboard đã đăng nhập vào khung để dụ ADMIN bấm. `script-src` vẫn cho `'unsafe-inline'`, vì Next nhúng dữ liệu RSC thành script nội dòng mà trang dựng tĩnh không có nonce theo request. Kèm `Referrer-Policy: no-referrer`, `X-Content-Type-Options: nosniff` và `Permissions-Policy` chỉ mở camera cho chính nó. Cookie refresh `SameSite=Strict`: `io.vn` nằm trong Public Suffix List, nên `app` và `api` cùng một site `cckiosk.io.vn`, còn một trang `*.io.vn` của người khác là khác site |
| DDoS lưu lượng | Không lớp nào trong app chặn được. DNS đi qua Cloudflare, `api` qua proxy của nó, nên IP thật của VPS không nằm trong bản ghi web. Giới hạn nói rõ ở đoạn *Cloudflare* dưới bảng |

**Chống spam, ba lớp, mỗi lớp chặn một thứ lớp kia không thấy.**
1. **Traefik, theo IP, trước Node.** Middleware `rateLimit` (trung bình 50 request/giây mỗi IP,
   cho bật 100) đứng trên router của `api`, nên một cơn lũ từ một IP dừng ở Traefik chứ không
   tốn một vòng Node nào. Mức ấy rộng có chủ ý: cả một văn phòng sau một NAT dùng chung nó.
   Traefik lấy IP theo đường request tới (`API_RATE_MIDDLEWARE`): đi thẳng thì là địa chỉ
   socket (`rate-direct`), sau Cloudflare thì là `CF-Connecting-IP` (`rate-cloudflare`), vì lúc
   ấy socket nào cũng là của Cloudflare và cả công ty sẽ chung một hạn mức.
2. **`api`, theo tài khoản, trên mọi route.** Một `ThrottlerGuard` toàn cục đếm theo `sub` của
   access token **đã kiểm chữ ký**, chưa đăng nhập thì theo IP; IPv6 gộp theo khối /64, vì một máy
   IPv6 tự đổi địa chỉ trong khối của nó. Kiểm chữ ký là bắt buộc: đếm theo `sub` tự khai thì kẻ
   tấn công đổi `sub` mỗi lần là không bao giờ chạm hạn mức. Mỗi hạn mức là **một bộ đếm cho mỗi
   người gọi, chung mọi route khai nó**: đếm riêng từng route thì hạn mức thật bằng con số khai
   nhân với số route. Bộ đếm nằm ở Redis (`RATE` trong `cache-keys.ts`), cửa sổ cố định: đếm trong
   bộ nhớ tiến trình thì mỗi lần deploy trả lại nguyên hạn mức, và hai bản `api` là hai hạn mức.
   Redis vắng thì hạn mức tạm mở (§4.6); lớp 1 vẫn đứng. Vượt hạn mức trả **429** `RATE_LIMITED`.

   | Hạn mức | Mặc định | Đếm theo | Áp ở |
   |---|---|---|---|
   | `API_REQUESTS_PER_MINUTE` | 600 | tài khoản, chưa đăng nhập thì IP | mọi route; 10 request/giây kéo dài, dư cho người thật kể cả khi dashboard tải lại theo feed |
   | `HEAVY_REQUESTS_PER_MINUTE` | 20 | tài khoản | việc lớn lên theo cỡ công ty: xuất và nhập file; thao tác trên một nhóm người (xếp phòng, mở đăng nhập, đăng ký mặt, cho nghỉ, xếp ca, tăng lương, cả lúc xem trước); duyệt nhiều đơn một lượt; dựng bảng công; tạo, chạy, chốt kỳ lương và gửi phiếu; cấp và mời tài khoản; sắp lại tổ chức; đồng bộ lại danh sách xuống một kiosk; quét theo lệnh. Báo cáo đọc thường không nằm trong đó, vì chúng đi qua cache (§4.9) |
   | `SEARCH_REQUESTS_PER_MINUTE` | 120 | tài khoản | `GET /search`: mỗi lần gõ đọc tới mười bảng (§9.20) |
   | `LOGIN_ATTEMPTS_PER_MINUTE` | 30 | IP | đăng nhập, đặt và đổi mật khẩu: chặn lũ và giá scrypt; rộng đủ cho cả văn phòng sau một NAT, vì lượt sai có bộ đếm riêng ở lớp 3 |
   | `MFA_ATTEMPTS_PER_MINUTE` | 20 | IP | ba cửa nhận mã sáu số: bước mã lúc đăng nhập, lần ghi danh, tạo mã dự phòng mới. Chặn một IP rải mã qua nhiều tài khoản; dò một tài khoản thì khoá theo tài khoản của §9.4 chặn trước |
   | `FORGOT_ATTEMPTS_PER_HOUR` | 5 | IP | quên mật khẩu |
   | `DEVICE_REGISTER_ATTEMPTS_PER_MINUTE` | 60 | IP | đăng ký kiosk |

   `POST /mqtt/auth` và `GET /health` không đếm: người gọi là broker và script deploy trong mạng
   nội bộ.
3. **Khoá theo tài khoản và theo IP, ở cửa nhận mật khẩu.** Hạn mức đăng nhập đếm theo IP, nên
   một cuộc dò mật khẩu rải qua nhiều IP nhắm vào một tài khoản lọt qua nó. Sai `LOGIN_LOCK_AFTER`
   (10) lần liên tiếp cho cùng một email thì email ấy khoá `LOGIN_LOCK_MINUTES` (15) phút: trả
   **429** `AUTH_LOCKED`, và không chạy scrypt. Bộ đếm nằm ở Redis theo **băm của email đã chuẩn
   hoá**, đếm cả email không tồn tại, nên việc có bị khoá hay không không tiết lộ tài khoản nào có
   thật. Đăng nhập đúng hoặc đặt lại mật khẩu thì xoá đếm. Khoá một tài khoản có thật để lại một
   dòng audit. Chiều ngược lại — một IP rải một mật khẩu qua nhiều tài khoản — lọt qua khoá theo
   email, nên lượt **sai** còn được đếm theo IP: `LOGIN_IP_MISSES` (50) lượt sai trong
   `LOGIN_LOCK_MINUTES` thì IP ấy nhận **429** `RATE_LIMITED` ở cửa đăng nhập và đổi mật khẩu tới
   hết cửa sổ, cũng không chạy scrypt. Lượt đúng không đếm và không xoá đếm của IP: cả văn phòng
   sau một NAT đăng nhập đúng thì không bao giờ bị chặn, còn một tài khoản thật không rửa được đếm
   cho kẻ dò đứng cùng IP. Redis mất khoá thì khoá được gỡ sớm, không bao giờ khoá nhầm ai: đúng
   vai "lớp chặn mất bộ đếm thì chỉ yếu đi" của §4.6.

**Cloudflare che web, không che broker.** Gói miễn phí chỉ proxy HTTP và HTTPS. `api` đi qua
proxy (đám mây cam), còn `mqtt` phải để "DNS only" vì cổng 8883 không qua được, nên **IP thật
của VPS vẫn tra được qua bản ghi `mqtt`**. Muốn che cả nó thì broker cần một IP riêng hoặc
Cloudflare Spectrum (trả phí). `app` cũng "DNS only": Vercel tự cấp chứng chỉ cho nó. Bật
Cloudflare kéo theo năm việc, làm cùng lúc:
- `deploy/.env` đặt `TRUST_PROXY_HOPS=2` (Cloudflare rồi Traefik) và
  `API_RATE_MIDDLEWARE=rate-cloudflare`.
- Traefik chỉ tin `X-Forwarded-For` từ dải IP của Cloudflare (`forwardedHeaders.trustedIPs`),
  khai sẵn trong `traefik.yml` từ trước khi bật, vì dải ấy không làm gì khi chưa có Cloudflare.
- Tường lửa VPS chỉ mở 80 và 443 cho dải IP của Cloudflare. Thiếu nó thì ai biết IP có thể gọi
  thẳng, tự khai `CF-Connecting-IP` và đi vòng qua hạn mức của Traefik. **`ufw` không làm được
  việc này**: Docker mở cổng bằng DNAT, gói tới container đi chuỗi `FORWARD` và không bao giờ gặp
  luật `ufw` ở `INPUT`, nên `ufw deny 443` không đổi gì. `traefik/cloudflare-only.sh` (chạy bằng
  root) đặt luật vào `DOCKER-USER`: gói vào từ card mạng ngoài với cổng đích gốc 80 hoặc 443
  (`conntrack --ctorigdstport`) mà nguồn ngoài dải thì bị bỏ. Dải đọc từ chính `traefik.yml`, một
  nguồn cho cả hai chỗ; đọc ra rỗng thì script dừng thay vì chặn hết. Luật iptables không sống
  qua reboot, nên script cài một unit systemd chạy lại nó mỗi lần Docker khởi động; đổi dải thì
  sửa `traefik.yml` rồi chạy lại script. 8883 và 22 không bị đụng. VPS không có IPv6 toàn cục,
  nên chỉ có luật IPv4.
- **Không** bật "Always Use HTTPS" của Cloudflare. Traefik đã tự chuyển 80 sang 443 và chừa đường
  `/.well-known/acme-challenge` cho HTTP-01 của Let's Encrypt; Cloudflare chuyển trước thì chứng
  chỉ gốc hết hạn sau 90 ngày mà không gia hạn được. Chế độ SSL của Cloudflare là "Full (strict)".
- **Tắt Browser Integrity Check và Bot Fight Mode.** Người gọi `api` phần lớn không phải trình
  duyệt: kiosk (`esp_http_client`), CI đẩy bản phát hành (`curl`), máy train đẩy model
  (`Python-urllib`, loại Cloudflare hay chặn theo chữ ký). Không máy nào trong số đó giải được
  một thử thách JavaScript.

### 7.3 Vòng đời thiết bị — từ dây chuyền tới lúc thu hồi

§7.2 nói JWT xoay vòng khi còn 7 ngày, nhưng **không nói cái JWT đầu tiên ở đâu ra**. Mục này
lấp chỗ đó, và ràng buộc thiết kế của nó là: **một máy xuất xưởng không được đòi ai gõ gì vào
nó**. Mọi giá trị riêng từng máy hoặc do phần cứng sinh ra, hoặc do máy tự xin, chứ không do
người cắm USB nhập tay — cách ấy không nhân lên được quá vài chục máy, và `app_console` vốn đã
bị `Kconfig` loại khỏi bản `prod`.

| Giá trị | Mỗi máy một khác | Tới thiết bị bằng cách nào |
|---|---|---|
| `deviceId` | Có | **eFuse MAC**, 0 thao tác (§6.2.1) |
| Cert CA của broker | Không | Nhúng trong firmware (`net_mqtt/certs/broker_ca.crt`) |
| `device/mqtt_uri` | Không | **`Kconfig` của `net_mqtt`**: `mqtts://mqtt.cckiosk.io.vn:8883`. NVS chỉ ghi đè khi khách tự dựng server, hoặc trên bàn thử (§6.2.1) |
| Địa chỉ API | Không | **`Kconfig` của `net_provision`**: `https://api.cckiosk.io.vn`. Cert của nó là Let's Encrypt, nên máy tin bằng bộ CA công khai của IDF, không bằng CA của broker |
| Token bootstrap | Không, theo **lô firmware** | Nhúng trong firmware, đổ vào lúc build từ `firmware/sdkconfig.secrets` — file **gitignore**, không bao giờ commit (§4.9) |
| `wifi/ssid`, `wifi/pass` | Có, theo nơi lắp | Người lắp gõ **trên màn kiosk** |
| `device/jwt`, `device/jwt_exp` | Có | Máy **tự xin** ở bước 3 và **tự đổi** ở bước 5 dưới đây. Tên đăng nhập MQTT là `deviceId`, mật khẩu là chính JWT ấy (§7.4) |
| `device/claim` — mã nhận máy | Có, **mỗi lượt đăng ký một mã** | Máy tự sinh 6 chữ số, hiện trên màn, gửi kèm lời xin; server chỉ giữ băm (đoạn *Mã nhận máy* dưới đây) |

**Sáu bước:**

1. **Xuất xưởng** — nạp firmware có Secure Boot v2 và Flash Encryption (§7.2). Không ai gõ gì
   riêng cho từng máy; hai máy cạnh nhau nhận đúng cùng một ảnh nhị phân.
2. **Lắp đặt** — cấp điện. Không có `wifi/ssid` thì kiosk mở thẳng màn hình chọn Wi-Fi.
3. **Đăng ký** — có mạng nhưng chưa có vé (không `device/jwt`, không `device/mqtt_pass`), kiosk
   **không nối broker** mà gọi `POST /devices/register` qua HTTPS, kèm token bootstrap,
   `deviceId`, số hiệu firmware và **mã nhận máy**. Máy chủ tạo bản ghi `pending`, giữ băm của
   mã, và trả **202** kèm `pollIntervalS` (`DEVICE_POLL_INTERVAL_S`, mặc định 5), chưa cấp gì.
   Kiosk hiện dải **"Chờ duyệt"** kèm `deviceId` và mã nhận máy của chính nó trên màn quét, rồi
   **hỏi lại đúng nhịp server đặt**, lệch ngẫu nhiên ±20% để một lô máy cắm điện cùng lúc không
   hỏi cùng nhịp. Máy giữ nhịp ấy trong khoảng [`NET_PROVISION_POLL_FLOOR_S`, trần lùi bậc], để
   một server trả 0 không biến kiosk thành vòng lặp; lời 202 không mang nhịp thì máy lùi bậc như
   dưới đây. Máy vẫn chấm công như lúc mất mạng: bản ghi xếp hàng trong LittleFS và lên sau khi
   có vé. Máy chủ trả **401** (token lô bị từ chối) thì dải đổi sang "Máy chủ không nhận firmware
   này" và hỏi ở nhịp trần — chỉ một bản OTA hay một lần nạp lại mới chữa được. Không tới được
   máy chủ, `429` hay `5xx` thì dải đổi sang "Chưa nối được máy chủ", mã ẩn đi, và máy **lùi
   bậc**: 10 s, nhân đôi mỗi lần tới trần 5 phút, ±20%. Riêng lúc mất hẳn Wi-Fi thì máy chờ link
   về rồi hỏi ngay, không ngồi hết nhịp lùi.
4. **Nhận máy** — admin thấy máy `pending` trong dashboard, bấm duyệt, **gõ mã nhận máy đang
   hiện trên màn kiosk**, rồi đặt tên người đọc được và vị trí. Sai mã thì không duyệt. Lần hỏi
   kế tiếp **mang đúng mã ấy**, trong vòng một nhịp `pollIntervalS`, trả **200** kèm JWT 90 ngày
   và `highestBoot`, nửa cao lớn nhất của các `localId` và `seq` sự kiện server đang giữ cho máy
   ấy; lời hỏi mang mã khác vẫn chỉ nhận 202.
   Kiosk có số đếm lần khởi động nhỏ hơn `highestBoot` thì nhảy lên trên nó trước tiên (§6.2.5),
   rồi ghi `device/jwt`, lấy `device/jwt_exp` từ claim `exp` của **chính JWT** chứ không cộng
   vào đồng hồ của mình (đồng hồ máy có thể chưa đúng lúc ấy), tắt dải chờ, nối broker, và
   **không bao giờ dùng lại token bootstrap**.
5. **Chạy và đổi vé** — MQTTS bằng `deviceId` cộng JWT. Khi `device/jwt_exp` chỉ còn
   `NET_PROVISION_RENEW_BEFORE_DAYS` (mặc định 7) ngày theo **giờ tin được** — NTP, hoặc header
   `Date` của `api` khi máy chưa từng có NTP (§4.5, ba nguồn giờ) —, `ota_task` cắt broker, gọi
   `POST /devices/me/token` bằng chính vé đang giữ, ghi vé mới vào `device/jwt` và
   `device/jwt_exp`, rồi nối lại. Lệnh `ROTATE_TOKEN` làm đúng việc ấy ngay lập tức. Không hỏi
   được thì giữ vé cũ, lùi bậc như bước 3 rồi thử lại; `api` trả **401** thì đi như bước 6. Một
   máy tắt quá 90 ngày thì vé chết thật và máy về bước 3: máy vắng mặt ba tháng phải có người
   nhận lại. `api` ghi `tokenIssuedAt` và `tokenExpiresAt` trong cùng lượt ghi `tokenHash`, cả lúc
   máy nhận vé ở bước 4 lẫn lúc đổi vé, và xoá cả ba cùng nhau khi thu hồi hay khi máy đã duyệt
   đăng ký lại; trang một máy đọc hai cột ấy để người quản trị thấy vé vừa đổi.
6. **Thu hồi** — admin gỡ máy: `api` xoá vé trên dòng, xoá cache xác thực của EMQX và **đá
   phiên đang mở** của máy (§7.4), nên máy mất broker ngay chứ không chờ tới lần nối sau. Kể cả
   khi lời gọi ấy hỏng, `api` bỏ mọi gói lên từ máy không `APPROVED`, và không gửi xuống nó danh
   sách nào: gán người hay đồng bộ lại vào một máy chưa duyệt hay đã thu hồi bị từ chối
   (`DEVICE_NOT_APPROVED`), nên một phiên sống sót không nhận được mẫu khuôn mặt nào. Kiosk nối
   lại thì bị từ chối, nhưng **không tự xoá vé ngay**: nó hỏi `GET /devices/me` bằng chính vé ấy,
   và chỉ khi câu trả lời là **401** mới xoá `device/jwt` rồi **quay về bước 3** với mã nhận máy
   mới. Cùng lúc ấy nó **xoá bảng khuôn mặt** và danh sách chờ đăng ký, đưa số phiên bản danh sách
   về 0, nên từ đó nó không nhận ra ai và không mở cửa; bản ghi chấm công chưa gửi thì giữ. Dòng
   trên dashboard tự về "Chờ duyệt" lúc máy xin lại, không cần tải lại trang. Duyệt lại thì
   heartbeat đầu tiên khai phiên bản 0 và server gửi lại cả danh sách (§7.5). Không hỏi được thì
   giữ vé và thử lại broker, hỏi lại tối đa mỗi phút một lần.

**Vé chết thì bảng khuôn mặt đi theo.** Một máy bị thu hồi là máy đã ra khỏi đội: có thể nó bị
mang đi, có thể nó sắp bị thanh lý. Giữ bảng thì nó vẫn nhận ra nhân viên và mở cửa cho họ ở bất
cứ đâu nó được cắm điện, và embedding của cả danh sách vẫn nằm trong flash. Xoá thì không mất gì:
server giữ mọi mẫu (`FaceTemplate`) nên lần duyệt lại nạp đủ trở lại. Luật áp cho mọi lời 401,
kể cả vé hết hạn ở máy tắt quá 90 ngày, vì máy không phân biệt được hai trường hợp và cả hai đều
có người đứng ra duyệt lại. Hai giới hạn nói rõ: máy mất mạng lúc bị thu hồi chỉ biết khi nó nối
lại, và cho tới lúc ấy nó vẫn mở cửa; còn byte đã xoá khỏi bảng chỉ thật sự không đọc được khi
Flash Encryption bật (E13-T3).

**Bản ghi làm ra trong lúc máy nằm ngoài đội thì không vào bảng chấm công.** `revoke` ghi
`revokedAt` và xoá `readmittedAt`; lần duyệt đầu tiên sau đó ghi `readmittedAt`. Bản ghi có giờ
nằm trong `[revokedAt, readmittedAt)` bị bỏ, kèm một dòng log. Hai cột riêng chứ không dùng
`approvedAt`, vì đăng ký lại sau khi mất NVS cũng xoá `approvedAt`, và làm thế thì các bản ghi
hợp lệ từ lần duyệt trước tới lúc mất NVS sẽ rơi vào khoảng bị bỏ. Máy vừa hết hạn vé mà không
bị thu hồi thì không có khoảng nào: bản ghi xếp hàng của nó lên đủ.

**Máy chờ duyệt hỏi đều theo nhịp server, còn lùi bậc chỉ dành cho lỗi.** Lời 202 nghĩa là
server sống và đang chờ một người, mà người ấy thường đang đứng ở dashboard, vừa gõ xong mã. Lùi
bậc cho lời 202 thì sau mười phút chờ, máy đã ở nhịp 5 phút, và dải "Chờ duyệt" nằm lì trên màn
thêm vài phút sau khi đã duyệt. Luồng đăng nhập trên TV làm đúng như mục này (RFC 8628, trường
`interval`): server đặt nhịp và có thể nâng nó lên khi quá tải. Số máy cùng chờ duyệt ở một thời
điểm chỉ đếm trên đầu ngón tay, nên nhịp 5 s không phải là tải.

**Vé cũ sống tới khi vé mới được dùng.** Server giữ `prevTokenHash` bên cạnh `tokenHash`. Đổi vé
chuyển băm hiện tại sang `prevTokenHash` và ghi băm của vé mới; cả hai cùng mở broker và
`/devices/me`, cho tới lần đầu vé mới được xuất trình thì `prevTokenHash` bị xoá. Thiếu cột này
thì một lần đứt mạng đúng lúc câu trả lời đang về là đủ: máy cầm vé đã bị thay, broker từ chối,
`/devices/me` trả 401, và máy rơi về `pending` chỉ vì mất một gói tin. Máy hỏi lại bằng vé cũ
(vì câu trả lời trước không tới) thì server cấp vé khác và **giữ nguyên** `prevTokenHash`, nên vé
bị lạc trên đường chết luôn. Thu hồi và đăng ký lại xoá cả hai cột.

**Cấp vé sau lần duyệt, hay đưa máy về `pending` vì mất NVS, đều đá phiên đang mở như thu hồi.**
Broker chỉ chấm vé lúc nối, còn `api` chỉ xét trạng thái máy (§7.4), nên một phiên mở bằng một vé
nay đã chết vẫn sống, và được nghe lại ngay khi máy được duyệt lại. Hai bước ấy vì thế xoá cache
xác thực rồi đá phiên của `deviceId` ấy, đúng thứ tự `revoke` dùng, và cũng là best effort như ở đó.

**Máy tự đổi vé, không chờ server bảo.** Máy đọc hạn từ chính JWT của nó, nên server không phải
nhớ vé nào hết hạn lúc nào, và không có bộ hẹn giờ nào phía server phải chạy đúng. Cái giá là
máy cần một đồng hồ tin được, và máy chỉ có RTC mà mạng chặn NTP thì không có. Nên máy như thế
so hạn vé với header `Date` của chính `api`: không so thì nó không bao giờ đổi vé, và ngày thứ
chín mươi vé chết, máy xoá sạch khuôn mặt rồi về `pending` dù chưa tắt ngày nào.

**Vì sao không xoá vé ngay khi broker từ chối.** EMQX trả **cùng một mã 5** cho vé sai và cho
lúc `api` không trả lời (đo 24/09 trên EMQX 6.3.1, §7.4). Xoá vé theo mã ấy là biến một lần
`api` khởi động lại thành **cả đội kiosk rơi về `pending`**, mỗi máy chờ một người bấm duyệt
lại. Hỏi `api` trước thì hai trường hợp tách ra được: `api` sống và bảo vé chết thì vé chết
thật; `api` không trả lời thì không ai biết gì, và không biết thì không xoá.

**Mã nhận máy buộc lần duyệt vào cái máy đang đứng trước mặt.** So `deviceId` bằng mắt không
chặn được gì: token lô rò ra là ai cũng đăng ký được một máy giả mang tên na ná, và một lần bấm
vội là máy giả có vé. Mã thì chỉ đọc được trên màn hình thật, nên máy không ai đứng trước mặt
thì không ai gõ được mã của nó. Đây là cách Hikvision (mã xác minh in trên tem) và Chromecast
(mã hiện trên TV) làm, chỉ khác chỗ mã sinh theo **từng lượt đăng ký** chứ không in cố định.
- **Máy sinh, server chỉ giữ băm.** Sáu chữ số ngẫu nhiên, lưu ở `device/claim` để khởi động
  lại không đổi mã giữa lúc người ta đang đọc; server giữ `sha256(deviceId:mã)`. Có vé thì máy
  xoá mã; vé chết thì mã mới đi cùng lượt đăng ký mới.
- **Vé chỉ giao cho đúng mã đã duyệt.** Server giữ băm qua lần duyệt, cấp vé cho lời hỏi mang
  đúng mã ấy, rồi mới xoá băm. Thiếu điều này thì mã chỉ buộc được lần bấm duyệt chứ không buộc
  được người nhận vé: giữa lúc duyệt và lần hỏi kế tiếp của máy thật, ai cầm token lô hỏi trước
  là lấy được vé. Mã hiện trên màn nên người đứng trước máy vẫn đọc được; chỉ cert riêng từng máy
  mới xoá nốt khe ấy (đoạn token bootstrap dưới đây).
- **Sai `DEVICE_CLAIM_ATTEMPTS` lần (mặc định 5) là khoá.** Lần hỏi kế tiếp của máy nhận **202
  kèm `claimRenew`**, máy bỏ mã cũ và hiện mã mới. Chỉ ADMIN duyệt được, nên đây không phải cửa
  cho kẻ đoán mò, mà để một mã gõ sai năm lần không nằm lì trên màn như thể vẫn còn đúng.
- **Không có mã là không duyệt được.** Một dòng `pending` mà server chưa nhận mã nào — do
  firmware cũ chưa gửi mã — trả `DEVICE_CLAIM_MISSING`, không có đường tắt.

**Vì sao cấp token sau khi duyệt chứ không trước.** Cấp trước thì một máy chưa ai nhận vẫn nối
được broker và đẩy dữ liệu vào, nên máy chủ phải chứa bản ghi của một thiết bị không ai chịu
trách nhiệm — hoặc phải đẻ thêm một tầng ACL riêng cho trạng thái `pending`. Giữ nó ở `202` thì
thiết bị chưa được nhận **không có gì để nối bằng**, và không cần ACL đặc biệt nào.

**Cái phân biệt "vừa được duyệt" với "đang chạy" là `tokenHash`, không phải trạng thái.** Một
máy `APPROVED` mà **chưa có** `tokenHash` là máy vừa được admin bấm duyệt và chưa kịp lấy token
— lượt hỏi kế tiếp mang đúng mã đã duyệt trả 200 và lưu băm của token vừa cấp. Một máy
`APPROVED` mà **đã có** `tokenHash` thì lẽ ra không bao giờ gọi lại `register` nữa, vì nó đã có
`device/jwt` trong NVS; gọi lại nghĩa là NVS đã mất. Thiếu cột này thì hai tình huống ấy trông
giống hệt nhau và máy chủ buộc phải đoán.

**`deviceId` quay lại sau factory reset là chuyện bình thường, không phải lỗi.** Nút BOOT giữ 5 s
(§2) — **chưa có trong firmware**, mới có ở hai test app — sẽ xoá `wifi`, `device` và bảng khuôn mặt, nhưng eFuse thì không xoá được, nên máy trở lại
bước 3 với **đúng cái tên cũ**. Máy chủ vì thế phải cho một `deviceId` đã biết đăng ký lại, đưa
bản ghi cũ về `PENDING` (xoá vé) và đòi duyệt lại từ đầu. Bản ghi chấm công cũ giữ nguyên `deviceId`
ấy và nằm trong lịch sử của chính thiết bị đó.

**Token bootstrap là mắt xích yếu nhất, và ghi ra đây để không ai tưởng nó mạnh.** Nó dùng chung
cho cả lô nên rò một máy là rò cả lô. Ba thứ giữ thiệt hại ở mức chấp nhận được: nó **chỉ gọi
được `POST /devices/register`** chứ không mở gì khác; máy đăng ký trộm nằm ở `pending` vĩnh viễn
cho tới khi một con người bấm duyệt; và Flash Encryption khiến không đọc được nó ra khỏi flash.
Xoay vòng nó là một bản OTA. Muốn chắc hơn thì phải **cấp cert riêng từng máy ngay trên dây
chuyền và dùng mTLS** — mạnh hơn hẳn, nhưng đòi một trạm nạp có CA riêng, nên để khi sản lượng
đủ lớn mới đáng.

**Điều token bootstrap rò rỉ làm được với máy đang chạy, nói rõ ra vì luật trên không nói.** Cầm
token lô cộng một `deviceId` đã biết, kẻ tấn công gọi `register` và đẩy đúng máy ấy **về
`pending`**: kiosk mất quyền, cả cửa ấy ngừng chấm công cho tới khi một người bấm duyệt lại. Đó
là **từ chối dịch vụ**, và là lựa chọn có chủ ý — vế còn lại là trả 200 kèm token mới cho bất kỳ
ai hỏi đúng `deviceId`, tức **mạo danh im lặng**. Giữa một sự cố nhìn thấy được và một vụ giả
danh không ai biết, mục này chọn cái nhìn thấy được. Không phân biệt được hai bên bằng cách nào
khác: một máy vừa factory reset và một kẻ mạo danh **đều** không xuất trình được token cũ — đó
là giới hạn của bí mật dùng chung cả lô, không phải của luồng này. mTLS ở đoạn trên là thứ xoá
hẳn cả hai.

### 7.4 Broker hỏi `api`, tài khoản dịch vụ ở lại bảng nội bộ

Hình dạng phía thiết bị chốt từ trước khi có `api`, và nó không đổi:

| Thứ | Giá trị |
|---|---|
| Cổng | `8883`, TLS |
| Cert CA | tự ký, nhúng trong firmware |
| Username | `deviceId` |
| Client ID | **bằng đúng username** |
| Password | JWT thiết bị của §7.3 |
| ACL | ghi `kiosk/{username}/up/#`, đọc `kiosk/{username}/down/#`, ngoài ra cấm |

**EMQX tra hai tầng theo thứ tự.** Tầng đầu là `built_in_database`, chỉ giữ tài khoản dịch vụ
`svc-*`. Tầng sau là `http`: EMQX gửi `username`, `password`, `clientid` tới
`POST /mqtt/auth` của `api`. Username không có trong bảng nội bộ thì tầng đầu bỏ qua và tầng sau
trả lời. `api` trả `allow` khi và chỉ khi đủ bốn điều: chữ ký JWT đúng `JWT_DEVICE_SECRET` và
chưa hết hạn; claim `deviceId` bằng username; máy đang `APPROVED`; sha256 của mật khẩu bằng
`tokenHash`, hoặc bằng `prevTokenHash` trong lúc đổi vé (§7.3 bước 5). Thiếu một điều là `deny`.

**Bảng nội bộ đứng trước là có chủ ý.** `api` tự nối broker bằng một tài khoản `svc-*`. Đặt
`http` lên trước thì `api` phải trả lời được cho chính mình trước khi nối được, và một lần `api`
khởi động lại kéo theo cả tài khoản vận hành lẫn `watch.sh`. Đứng sau thì `api` chết chỉ làm
kiosk mất đường lên. Kiosk vốn đã có hàng đợi offline cho đúng tình huống ấy.

**Client ID phải bằng username.** EMQX nhận ra phiên theo client ID. Một máy có vé thật mà nối
bằng client ID của máy khác sẽ **cướp phiên của máy kia**: máy kia bị đá ra và lệnh `down/` của
nó rơi vào tay kẻ cướp. ACL chỉ chặn theo username nên không bắt được chuyện này; phép so ở
`/mqtt/auth` bắt được.

**Đo 24/09 trên chính EMQX 6.3.1**, bằng một broker thử và một server giả trả `allow`/`deny`:

- `${BIẾN}` trong `emqx.conf` **không** được thay bằng biến môi trường: node không lên nổi,
  báo `failed_to_resolve`. Nên file giữ URL production `http://api:3000/mqtt/auth`, còn stack dev
  (api chạy trên máy chủ nhà) đè bằng `EMQX_AUTHENTICATION__2__URL`. Cơ chế đè theo chỉ số mảng
  của EMQX đã chạy được.
- Vé sai, client ID lệch, và `api` không trả lời đều ra **cùng mã CONNACK 5** (`not authorized`).
  Vì thế kiosk phải hỏi `api` trước khi kết luận vé đã chết (§7.3 bước 6).
- `api` không trả lời thì EMQX **từ chối**, không cho qua (`ignore_backend_failures = false`),
  trừ một ngoại lệ: kết quả `allow` được cache **1 phút** (`authentication_settings.node_cache`,
  cũng là mặc định của image). Một vé vừa đúng vẫn nối lại được trong phút ấy, nên thu hồi phải
  xoá cache trước khi đá phiên. Cả hai giá trị được ghi thẳng vào `emqx.conf`, để người đọc thấy
  mà không phải đi tìm mặc định.

**`/mqtt/auth` không ra internet.** EMQX gọi thẳng `api:3000` trong mạng compose. Router của
Traefik cho `api` loại tiền tố `/mqtt` **không phân biệt hoa thường** (`PathRegexp` với `(?i)`),
nên từ ngoài vào đường ấy là 404. `PathPrefix` phân biệt hoa thường trong khi Express định tuyến
không phân biệt, nên với nó `/MQTT/auth` vẫn lọt vào. Để nó mở thì nó thành một cái máy trả lời
"vé này còn sống không" cho bất kỳ ai.

**Thu hồi cắt phiên đang mở, vì broker chỉ chấm vé lúc nối.** Đo 24/09 trên production: máy
đã `REVOKED`, vé đã xoá, mà phiên MQTT mở trước đó vẫn sống. Trong 15 phút server nhận 16
heartbeat, vẫn đánh dấu máy `online` và vẫn đồng bộ danh sách cho nó, còn kiosk đang chạy ổn thì
không bao giờ tự nối lại để bị từ chối. Nên `revoke` làm ba việc theo thứ tự: ghi dòng (từ lúc
ấy `/mqtt/auth` trả `deny`), gọi `POST /api/v5/authentication/node_cache/reset`, rồi
`DELETE /api/v5/clients/{deviceId}`. Xoá cache đứng trước, vì esp-mqtt nối lại sau vài giây và
một kết quả `allow` còn trong cache sẽ cho vé đã chết vào lại. Cả hai lời gọi đi trong mạng
compose tới `emqx:18083`; cổng ấy vẫn không ra ngoài.
- **`api` đăng nhập bằng chính tài khoản dashboard** (`EMQX_API_USERNAME`, `EMQX_API_PASSWORD`;
  compose đổ `EMQX_DASHBOARD_PASSWORD` sẵn có trong `deploy/.env` vào đó), không đẻ thêm một
  khoá API. Một khoá API có đúng quyền ấy cũng là một bí mật nữa phải sinh, giữ và xoay vòng.
  Bản `production` thiếu hai biến này thì `api` chết lúc boot; môi trường khác thiếu thì
  `revoke` chỉ ghi dòng và báo trong log.
- **Đá hỏng thì dòng vẫn là phán quyết.** Lời gọi REST là best effort: EMQX không trả lời thì
  `revoke` vẫn thành công, và lưới đỡ phía `api` là **chỉ nghe máy `APPROVED`**. Mỗi gói lên tra
  trạng thái máy theo khoá chính trước khi đi tiếp, và gói của máy khác `APPROVED` bị bỏ kèm một
  dòng log. Một phiên sót lại vì thế không ghi được chấm công, không bật được `online`, không
  kéo được danh sách. Máy lạ vì thế không đẻ ra được dòng `pending` qua broker; broker vốn đã
  không cho máy chưa duyệt vào.

**ACL phải có hai vai, không phải một.** Luật theo `${username}` nhốt mỗi máy trong nhánh của
chính nó, và đó đúng là thứ cần cho thiết bị. Nhưng `api` phải đọc bản ghi của
**mọi** kiosk — `kiosk/+/up/#` — và đẩy lệnh xuống **mọi** kiosk — `kiosk/+/down/#`. Luật của
thiết bị không cho phép chuyện đó, nên thiếu vai dịch vụ thì `{deny, all}` chặn backend ngay từ
gói SUBSCRIBE đầu tiên. Đây là lỗ hổng lộ ra khi viết `svc_sync`, không phải khi làm E11: nếu để
tới lúc ấy mới phát hiện thì nó xuất hiện dưới dạng "backend không nhận được gì" với broker
lặng thinh.

| Vai | Tên đăng nhập | Được đọc | Được ghi |
|---|---|---|---|
| Thiết bị | `kiosk-<12 hex>` hoặc serial do vận hành đặt | `kiosk/{chính nó}/down/#` | `kiosk/{chính nó}/up/#` |
| Dịch vụ | **`svc-<tên>`** | `kiosk/+/up/#` | `kiosk/+/down/#` |

**Thiết bị chỉ ghi `up/` và chỉ đọc `down/` của chính nó.** Mọi topic máy gửi, kể cả di chúc
`status`, nằm dưới `up/`, và mọi topic máy nghe nằm dưới `down/` (`mqtt_topics.yaml`), nên luật
hẹp này không chặn gì máy thật cần. Luật rộng `kiosk/{chính nó}/#` thì cho một vé đọc trộm ghi
được lên `down/` của chính máy ấy: một tin giữ lại trên `down/ota` hay `down/cmd` nằm chờ ở
broker, và máy thật nhận nó ở lần nối sau như thể server vừa gửi.

**Vai dịch vụ bị cấm ghi lên `up/` một cách tường minh**, dù nó chẳng cần tới. Lý do là bất
đối xứng của hai chiều: một bản ghi trên `up/` là **lời khai của thiết bị** — nó đi vào bảng
chấm công và trở thành bằng chứng ai có mặt lúc mấy giờ. Một tiến trình phía máy chủ bị chiếm
mà vẫn giả được `up/attendance` thì bảng chấm công không còn nói lên điều gì. Luật `deny` đặt
**trước** hai luật `allow`, vì EMQX đọc file ACL từ trên xuống và dừng ở luật khớp đầu tiên.

**Tiền tố `svc-` là tên dành riêng, và `api` là chỗ giữ nó.** ACL cấp quyền dịch vụ theo
**username**, và `/mqtt/auth` trả `allow` cho mọi `deviceId` đã duyệt. Nếu một máy được phép
tên `svc-sanh` thì chỉ cần một lần admin duyệt vội là nó đọc được mọi `up/` và ghi được mọi
`down/` của cả đội: mở mọi cửa, cấy mặt vào mọi kiosk. Token lô nằm trong mọi firmware nên ai
cũng đăng ký được một tên như vậy. Hai chốt, ở đúng hai chỗ có thể sinh ra một phiên như thế:
`POST /devices/register` từ chối `deviceId` mở đầu bằng `svc-` (`DEVICE_ID_RESERVED`), và
`/mqtt/auth` trả `deny` cho username ấy dù dòng trên bảng nói gì. Tài khoản `svc-*` thật chỉ đến
từ `built_in_database`, tầng đứng trước `http`, nên hai chốt không chặn nhầm nó. Firmware không
cần phép kiểm riêng: máy khai `svc-` chỉ bị từ chối lúc xin vào.

**`deploy/watch.sh` là vai dịch vụ ấy dùng bằng tay.** Nó đăng nhập `svc-ops` với
`EMQX_OPS_PASSWORD` trong `deploy/.env` rồi nghe `kiosk/+/up/#`. Đường thay thế — bật
`emqx ctl trace` theo client — **chết cùng container**: một lần `docker compose up -d
--force-recreate` để đổi ACL là trace biến mất mà không báo gì, và người đang `tail -f` chỉ thấy
một file đứng im. Tài khoản thì nằm trong `built_in_database` trên volume `emqx-data`, nên nó
sống qua restart.

**`gen_certs.sh` sinh CA và cert máy chủ, `certs/` không bao giờ commit.** `.gitignore` chặn
`*.pem`, `*.key`, `*.crt`. Ngoại lệ đúng một file: **cert CA là công khai** và firmware cần nó
lúc biên dịch để nhúng, nên bản sao ấy nằm trong cây firmware và được commit; khoá riêng của CA
cùng cặp khoá máy chủ thì không rời `deploy/emqx/certs/`.


### 7.5 Vòng đời nhân viên — server giữ danh tính, máy giữ khuôn mặt

**Kiosk không bao giờ tự đặt `employee_id`.** Hai lần thử đều hỏng.
- Lấy "một hơn mã lớn nhất trong bảng" thì hai máy **cùng sinh ra id 1 cho hai người khác
  nhau**, và lúc gộp dữ liệu lên server không có cách nào tách ra.
- Dời sang dải riêng từ `0x80000000` trở lên, có muối theo máy, thì tránh được đụng số giữa các
  máy, nhưng `Employee.id` của server là `Int`. Một mã như vậy **không có chỗ nào để ghi**. Đo
  24/09 trên production: 125 bản ghi chấm công của những người thêm tại máy (id 2.659.516.416)
  đều bị Postgres từ chối. Kiosk vẫn thấy chúng đã được broker nhận, nên chúng mất mà không ai
  hay.

Nên máy chỉ đăng ký người server đã giao. Contract chốt `employeeId` trong đúng dải `Int` của
server, 0…2.147.483.647: một payload vượt dải bị từ chối ngay ở cửa, trước khi chạm tới cơ sở
dữ liệu.

**Chia vai theo vòng đời, không theo nơi bấm nút.** Một nhân viên tồn tại trong công ty nhiều
năm; một template khuôn mặt tồn tại trên **một máy cụ thể** và mất khi máy hỏng. Hai thứ vòng
đời khác nhau thì không được chung một bản ghi:

| Thứ | Chủ sở hữu | Khoá |
|---|---|---|
| Nhân viên tồn tại, tên, mã nhân sự | **server** | `employeeId` do server cấp |
| Khuôn mặt đã có trên máy nào chưa | **server**, một dòng cho mỗi cặp | `(employeeId, deviceId)` |
| Template thật | máy, và bản sao ở server | `(employeeId, embeddingVersion, templateIdx)` |

**Trạng thái "đã thêm" phải theo từng máy, không phải một cờ.** Một fleet 5 kiosk thì "đã thêm"
không trả lời được câu "thêm ở đâu". Dựng nó thành cờ boolean là thứ sẽ phải đập đi ngay khi
gắn máy thứ hai.

**Ai ghi danh được, và họ nhìn thấy gì để làm việc đó.** Đặt một người mới lên kiosk là việc
của bàn nhân sự, nên `HR` ghi danh được. Nhưng §9.15 xếp trang `Kiosk` cho **một mình `ADMIN`**,
và hai điều đó không mâu thuẫn: cái danh sách HR cần là **"gán được vào máy nào"**, không phải
bảng fleet. Nên đó là một đường riêng của chính phân hệ ghi danh, trả về **mã và tên của những
máy đã duyệt**, chứ không phải `GET /devices` nới rộng ra cho HR. Nới một đường đọc để một màn
hình khỏi vỡ là cách một bảng vai mục đi.

**`tokenHash` của thiết bị không bao giờ rời máy chủ.** Nó là băm của chứng chỉ mà kiosk dùng để
tự xưng; một đường đọc trả cả dòng thì trả luôn cả nó. Cùng luật `User.passwordHash` đã theo, và
cùng lý do: một giá trị chỉ dùng để **so** thì không có ai ở phía ngoài cần đọc. Đường đọc thiết
bị vì thế **kê tên cột**, không lấy cả dòng — kê tên thì thêm một cột bí mật vào bảng không tự
động đẩy nó ra ngoài.

**Người vận hành *chọn* nhân viên, không *gõ* UID.** Gõ tay một mã dài trên bàn phím cảm ứng là
mời gọi gõ nhầm — mà gõ nhầm ở đây nghĩa là **buộc khuôn mặt người này vào hồ sơ người kia**, một
lỗi im lặng và nghiêm trọng: người A chấm công ra tên người B, và không ai phát hiện cho tới khi
đối chiếu bảng lương. Nên server đẩy xuống **danh sách đang chờ đăng ký ở chính máy này**, màn
hình hiện tên, người vận hành bấm chọn. Nếu buộc phải gõ thì gõ **mã ngắn** rồi màn hình **hiện
tên lấy về để xác nhận trước khi chụp** — mấu chốt là con người phải thấy tên trước khi khuôn
mặt bị gắn vào đó.

**Tên hiển thị lấy từ server, không gõ lại ở máy.** Server đã có tên. Gõ lại là tạo hai cách
viết cho một người, mà cái hiện trên màn hình sau khi khớp lại là cái gõ ở máy. Máy không có ô
gõ tên nào.

**Báo "đã thêm" phải đi đường ít nhất một lần.** Máy có thể đăng ký lúc rớt mạng. Nếu tin báo
ấy là một `publish` bắn đi rồi quên thì trạng thái trên server **lặng lẽ lệch** với thực tế dưới
máy, và không ai biết cho tới khi ai đó không chấm được. Hàng đợi của nó là **chính bảng khuôn
mặt**: mẫu chụp tại máy mang cờ `UNREPORTED` (§6.2.4), `sync_task` gửi từng mẫu mang cờ khi có
broker, và chỉ gỡ cờ **sau** puback. Mẫu đã nằm sẵn trong bảng nên không phải chép embedding
sang một file thứ hai. Mất điện giữa puback và lúc ghi bảng thì mẫu được gửi lại, và server
nhận ra trùng theo `(employeeId, templateIdx, updatedAt)`.

**Xoá là chiều nguy hiểm nhất, và nó phải *hội tụ* chứ không *áp delta*.** Một lệnh xoá gửi lúc
máy đang mất mạng mà chỉ gửi một lần thì **không bao giờ tới**, và hậu quả là khuôn mặt người đã
nghỉ việc vẫn mở được cửa — hỏng nặng nhất mà hệ này có thể hỏng. Nên máy không chỉ nghe lệnh
xoá: nó mang **số hiệu phiên bản danh sách** trong `heartbeat`, server thấy số cũ thì đẩy phần
còn thiếu xuống, **kể cả các lượt xoá**. Máy mất mạng một tuần rồi nối lại vẫn tự về đúng trạng
thái.

`storage_face_record_t` đã có `STORAGE_FACE_FLAG_DELETED`, nên bia mộ có sẵn ở tầng lưu trữ:
xoá mềm giữ được `employeeId` để đối chiếu, và `compact()` dọn khi quá 30% (§6.2.4).

**Gỡ một người khỏi máy và lấy lại mẫu chỉ làm từ dashboard, không làm ở màn hình máy.** Menu
kiosk không khoá: ai đứng trước máy cũng chạm được nút ba gạch. Một nút "Chụp lại" ở đó là để
người lạ chụp mặt mình vào hồ sơ người khác, và phiên mới thay mẫu của người ấy ở **mọi cửa**
(bước 3 dưới đây); một nút "Xoá" là để họ gỡ đồng nghiệp khỏi cửa. Khoá màn hình cũng không đủ,
vì mọi thao tác ở máy đi lên server thành một tin `up/enroll`, mà đó đúng là thứ một vé đọc trộm
khỏi flash gửi được mà không cần chạm màn (E13-T3). Nên **không tin nào từ kiosk đổi được ai đứng
ở cửa nào**: chỉ `HR` và `ADMIN`, đã qua xác minh hai bước (§7.2), bấm trên trang nhân viên, và
trang ấy dùng được trên điện thoại khi người bấm đứng ngay cạnh máy (§9.21).

Gỡ trên dashboard chuyển cặp máy–người sang `REVOKED` và ghi lúc gỡ vào `revokedAt`, rồi lệnh xoá
chảy xuống theo đúng đường hội tụ, kèm một dòng audit mang người bấm. Lúc gỡ là mốc server dùng
để nhận hay bỏ những lượt chấm công cửa ấy còn gửi lên cho người đó (§9.8). Mẫu trên server
**không** bị xoá, vì cửa khác còn dùng; xoá sinh trắc học của một người trên mọi máy là việc khác,
cũng làm từ dashboard (§9.19). Một kiosk còn chạy firmware có nút xoá mà gửi `DELETE_EMPLOYEE` lên
thì server không gỡ ai: nó đẩy cho đúng cửa ấy thứ nó đang giữ cho cặp đó (bước 4 dưới đây), nên
người bị xoá ở máy được trả lại.

Cái giá nói rõ: hết đường chụp lại tại chỗ lúc mất mạng, và chụp lại cần một người có quyền bấm.
Thứ còn hở là **lần chụp đầu**: người đang nằm trong danh sách chờ thì ai đứng trước máy cũng chụp
được cho họ, từ lúc HR gán tới lúc chụp xong. Cửa sổ ấy ngắn khi HR gán lúc người ấy đang có mặt.

**Lấy lại mẫu là một trạng thái riêng, `RETAKE`, không phải gán lại từ đầu.** Người đổi kiểu tóc,
đeo kính mới, hay mẫu cũ chụp tối thì cần chụp lại, nhưng trong lúc chờ họ vẫn phải chấm công
được. `ASSIGNED` nghĩa là "chưa có mặt", nên đặt lại về đó là tuyên bố sai. Luồng:
1. **Một nơi bấm: dashboard.** Trang nhân viên, nút "Lấy lại mẫu" ở từng máy. Server chuyển cặp
   từ `ENROLLED` sang `RETAKE` rồi đẩy `ASSIGN` xuống, và máy đưa người ấy vào danh sách chờ, ghi
   là chụp lại. Một `RETAKE` tới trên `up/enroll` — chỉ firmware cũ còn gửi — không đổi trạng thái
   nào: cặp đang `ASSIGNED` hay `RETAKE` thì server gửi lại `ASSIGN`, còn lại thì gửi `REVOKE` để
   máy bỏ dòng chờ nó đã tự thêm.
2. **Mẫu cũ dùng tiếp tới lúc chụp xong.** Mẫu mới ghi vào dải `template_idx` còn lại (0–2 hoặc
   3–5, §6.2.4). Chụp đủ thì máy xoá dải cũ; bỏ dở thì máy xoá dải mới, còn dải cũ nguyên vẹn.
3. **Server chỉ nhận mẫu từ cửa đang được giao chụp.** Một lần chụp là một phiên: mọi mẫu của nó
   mang chung `updatedAt`. Cặp ở `ASSIGNED` hoặc `RETAKE` mà nhận một phiên khác phiên đang giữ
   thì phiên ấy thắng: server xoá mọi mẫu cũ cùng model của người đó, ghi mẫu mới, chuyển cặp
   sang `ENROLLED`, rồi đẩy `DELETE_EMPLOYEE` kèm mẫu mới sang mọi cửa khác cùng model. Cửa ấy ghi lại phiên nó
   vừa mở và lúc mở (`DeviceEnrollment.sessionAt`, `sessionOpenedAt`). Sau đó chỉ **chính cửa đã
   mở phiên**, trong `ENROLL_SESSION_MINUTES` (10) phút kể từ lúc mở, mới được thêm mẫu của phiên
   ấy: mẫu thứ hai, thứ ba hoặc một bản gửi trùng. Giờ bắt đầu phiên được phát tới mọi kiosk cùng
   mẫu, nên nếu chỉ so giờ thì một kiosk bị lấy vé sẽ ghi đè mẫu của bất kỳ ai nó giữ bằng mặt kẻ
   gian. Không so điểm, vì mẫu chụp tại kiosk luôn mang điểm 255.
4. **Từ chối thì máy về đúng thứ server giữ.** Cặp đã `REVOKED` thì server đẩy `DELETE_EMPLOYEE`
   cho cửa vừa báo; cặp `ENROLLED` ở một phiên khác thì server đẩy `DELETE_EMPLOYEE` rồi các mẫu
   nó đang giữ. Cả hai đều tăng `rosterVersion` như mọi lệnh khác.

**Template có rời khỏi máy không — đây là quyết định về quyền riêng tư, không phải kỹ thuật.**
Nếu có: máy thứ hai nhận được người mà không phải chụp lại, và máy cháy flash thì khôi phục
được. Nếu không: mỗi người phải đứng chụp ở từng máy, và một lần hỏng flash là mất sạch. Bản
thân `enroll_payload.schema.json` đã có `embedding` cùng `updatedAt` — người viết schema đã giả
định template có đi. **Chốt: template đi lên**, và vì nó là **dữ liệu sinh trắc**, server phải
mã hoá lúc lưu và không bao giờ trả nó ra API đọc thường.

**Chụp được lúc mất mạng, nhưng chỉ cho người server đã giao.** Không gian id sạch nhờ
`employeeId` luôn đến từ `ASSIGN` của server, chứ không nhờ việc bắt máy phải có mạng lúc chụp.
Nên người đã nằm trong danh sách chờ thì chụp được cả khi mất mạng: máy dùng mẫu mới ngay và báo
lên khi có broker. Cái giá nói rõ: nếu trong lúc ấy người đó bị gỡ khỏi máy, server từ chối
phiên chụp và máy xoá mẫu theo (bước 4 ở trên), nên người vừa chụp sẽ thấy máy không còn nhận
ra mình. Danh sách chờ nằm ở `device/pending` (§6.2.1) để khởi động lại lúc mất mạng không làm
nó rỗng. Một mẫu server đẩy xuống (`UPSERT`) gỡ người ấy khỏi danh sách chờ, vì cửa này đã có
mặt họ (§9.23 luật 7). Danh sách chứa **64 người**: một đợt tuyển vài chục người gán cùng lúc vào
một cửa là việc thường, và một danh sách tám chỗ đã làm người thứ chín trở đi rơi mất. Đầy rồi
thì lệnh `ASSIGN` vẫn được **đếm** — số đang giữ vẫn tiến — và máy báo `ROSTER_REJECTED`; không
đếm thì heartbeat tụt lại, server phát lại cả danh sách mỗi ba mươi giây, và mỗi lượt ghi lại cả
bảng mặt xuống flash.

**Xoá người máy không giữ là xoá xong.** `DELETE_EMPLOYEE` cho người chưa từng có mặt ở cửa này
— gỡ một người còn đang chờ chụp — là trạng thái đích đã đạt, không phải lỗi; coi nó là lỗi thì
số đang giữ không tiến và một lượt thu hồi kéo theo một lượt đồng bộ lại toàn phần. Lệnh ấy cũng
**gỡ người đó khỏi danh sách chờ**: người bị thu hồi hay đã rút đồng ý không được còn đứng trong
danh sách chụp của bất kỳ cửa nào (§9.19).

**Máy chủ nghe kiosk bằng một phiên bền, và chỉ ack khi đã ghi xong.** Kiosk bỏ một bản ghi khỏi
hàng đợi của nó ngay khi broker ack, nên đường nghe phía `api` không được là chỗ tin rơi mất. Nó
nối với `clientId` cố định (`MQTT_CLIENT_ID`), phiên không sạch và có hạn sống, nên tin đến lúc
`api` đang khởi động lại — mỗi lần deploy — nằm chờ ở broker thay vì bị vứt; và nó chỉ trả ack
cho broker **sau khi** trình xử lý của tin ấy chạy xong, nên một lần chết giữa chừng làm tin được
giao lại. Mọi trình xử lý vì thế phải chịu được giao hai lần — chấm công đã khử trùng theo
`(deviceId, localId)`, mẫu chụp theo phiên (bước 3 ở trên). Tin của một cửa xử lý đúng thứ tự tới,
các cửa không chờ nhau. Một tin cứ hỏng thì thử lại, giãn từ 1 s tới 30 s; lần thử chỉ tính khi
cơ sở dữ liệu còn trả lời, nên Postgres sập không làm rơi lượt quẹt nào, và sau năm lần tính thì
ghi log rồi ack để một tin độc không chặn cả hàng. Broker giữ tối đa 10.000 tin mỗi phiên và
**không** xếp tin QoS 0 vào đó, để heartbeat không đẩy lượt quẹt ra khỏi hàng; nó không lưu phiên
xuống đĩa, nên chính broker khởi động lại vẫn mất những gì đang chờ. Trong e2e mỗi tiến trình có
`clientId` ngẫu nhiên và phiên sạch, vì các bộ test chạy song song sẽ giật phiên của nhau.

**Heartbeat giữ lại không phải dấu hiệu sống.** Heartbeat là tin retained để bảng fleet có trạng
thái mới nhất ngay lúc mở, nên broker phát lại bản cũ mỗi lần `api` nối lại. Một bản tin mang cờ
retained không cập nhật `lastSeenAt`, `online`, `bootedAt`, và không kích hội tụ; không thì sau mỗi
lần deploy một kiosk đã tắt hiện là đang chạy, và một lượt đồng bộ lại thừa được bắn xuống. Nó vẫn
ghi các số phiên bản firmware, model, embedding, vì đó là trạng thái chứ không phải lần gặp. Bản
`status` giữ lại vẫn đặt `online`, vì di chúc của broker là sự thật, nhưng cũng không tính là một
lần gặp.

**Đổi model nhận diện là đổi không gian embedding, nên mỗi người giữ một bộ mẫu cho mỗi model còn
máy chạy.** Mẫu chỉ so được với mẫu cùng model. Vì vậy `FaceTemplate` mang `embeddingVersion` của
model đã sinh ra nó, và trong lúc đội máy chuyển model một người có hai bộ cùng lúc. `faces.bin` ghi
model nhận diện đã sinh ra các mẫu của nó (§6.2.4). Lúc khởi động, model đang chạy khác model của
bảng thì máy bỏ mọi mẫu — kể cả mẫu chưa báo — và đặt `roster_ver` về 0. Máy chủ thấy số lùi thì đồng
bộ lại: người có bộ đúng model của cửa ấy được gửi bộ ấy, người chưa có thì nhận `ASSIGN`, vào danh
sách chờ chụp lại, và cặp máy–người về `ASSIGNED`.

Một lần chụp chỉ thay bộ cùng model với cửa chụp; bộ của model khác giữ nguyên. Nên máy còn chạy
model cũ vẫn nhận người đã lấy mặt mới ở máy khác, kể cả sau một lượt đồng bộ lại, và chụp lại ở máy
cũ không xoá mặt mới. Lan mẫu (§9.23 luật 7) chỉ đẩy mẫu sang cửa cùng model. Bộ của một model không
còn máy nào trong đội chạy thì lượt dọn đêm xoá thật (§9.19); còn một máy đã duyệt chưa khai model thì
lượt ấy không xoá gì, vì không ai biết máy ấy chạy model nào. `Employee.embeddingVersion` chỉ còn
nghĩa là model của bộ chụp gần nhất.

**Bước cập nhật đổi model nhận diện của một máy luôn cần xác nhận, nhưng không bắt cả đội đi cùng
lúc.** Máy chủ biết một bản model có đổi nhận diện hay không, vì `Release` mang `embeddingVersion` đọc
từ header của chính file model; một bên chưa biết `embeddingVersion` thì tính là đổi. Người bấm xác
nhận rằng ai chưa có mặt trên model mới phải lấy mặt lại một lần, ở máy nào chạy model ấy cũng được,
và mỗi người như vậy nhận một việc nhắc `FACE_RECAPTURE` (§9.21.4). Thường thì cả đội cùng đi bằng
*Cập nhật tất cả*. Một máy lỡ lượt ấy vì offline thì cập nhật riêng để nhập lại đội; lúc đó phần lớn
mọi người đã có mặt mới, nên máy nhận họ ngay sau lượt đồng bộ lại.

**Hai luật khó nhất đã nằm sẵn trong `enroll_payload.schema.json` từ trước**, và chúng đúng:
`embeddingVersion` — *"A kiosk running a different model must refuse the template rather than
compare across models"* — và `updatedAt` — *"the kiosk keeps the newer of two conflicting
pushes"*. Cùng với `REPLACE_ALL` cho đường resync toàn phần, ba thứ ấy là xương sống của đồng bộ
và không phải nghĩ lại.

**Ba thứ hợp đồng còn thiếu, nay chốt:**

| Thêm | Ở đâu | Làm gì |
|---|---|---|
| Topic `kiosk/{deviceId}/up/enroll` | `mqtt_topics.yaml`, QoS 1 | Chiều lên: máy báo mẫu vừa chụp cho một người server đã mở phiên chụp |
| `rosterVersion` | `enroll_payload` **và** `heartbeat` | Con trỏ hội tụ |
| `ASSIGN` / `REVOKE` | enum `op` | Server báo trước "máy này sắp đăng ký người X, tên là Y" |

**`rosterVersion` là con trỏ, không phải số phiên bản để so sánh chơi.** Mỗi lệnh server đẩy
xuống mang theo **số mà máy sẽ đứng ở đó sau khi áp xong**; máy lưu lại và khai trong mọi
`heartbeat`. Server thấy số cũ hơn số nó giữ cho máy ấy thì đẩy đúng phần còn thiếu. **Không cần
ack riêng cho từng lệnh**: chính heartbeat là ack, và nó lặp mỗi 30 giây nên một lần rơi gói tự
lành. Đây đúng hình dạng con trỏ `cursor.bin` của §6.2.5, chỉ chạy ngược chiều.

**`ASSIGN` là thứ bỏ được phép gõ UID.** Server đẩy xuống `employeeId` kèm `fullName` mà không
kèm embedding; máy hiện thành danh sách chờ, người vận hành bấm chọn rồi chụp. `REVOKE` rút lại
khi phân công đổi. Nhờ vậy id **luôn do server cấp**.

**Máy áp đủ sáu lệnh của `down/enroll`**: `UPSERT`, `DELETE_EMPLOYEE`, `DELETE` một template,
`REPLACE_ALL`, `ASSIGN` và `REVOKE`; nó khai `rosterVersion` trong heartbeat và báo lên
`up/enroll` sau mỗi lần đăng ký tại chỗ.

### 7.6 Đổi Wi-Fi trên màn hình, không qua dây

**Console USB là công cụ bàn thí nghiệm, không phải sản phẩm.** `set wifi ssid` đổi được mạng mà
không phải nạp lại firmware, và điều đó đúng — nhưng nó đòi cắm cáp vào một máy tính có ESP-IDF.
Kiosk treo trên tường trong phòng khác thì không ai làm được thao tác ấy, và đó là lúc cần đổi
mạng nhất: công ty đổi router, đổi mật khẩu, dọn sang phòng mới.

Màn hình **Wi-Fi** làm đúng việc một chiếc điện thoại làm, và chủ repo chốt 09/10 là làm **trọn**
như điện thoại: quét, liệt kê, chạm chọn, gõ mật khẩu, kết nối; nhớ những mạng đã vào được và tự nối
lại; chạm mạng đang nối thì xem thông tin của nó; quên một mạng. Đây là bàn phím duy nhất của kiosk.
Mật khẩu Wi-Fi cần cả hoa, thường, số và ký hiệu, nên bàn phím có bốn bộ ký tự: thường, hoa, số với
ký hiệu hay gặp, và bộ ký hiệu thứ hai cho `. , / % = [ ]` cùng phần còn lại của bàn phím ASCII.
Ô mật khẩu dài hơn ô thì hiện phần **cuối**, vì đó là chỗ người gõ đang nhìn.

**Nó vào từ Cài đặt, không từ menu gốc** (§4.5.5h.4): Wi-Fi là thuộc tính của máy, không phải
một việc người vận hành mở máy ra để làm.

**Cường độ sóng vẽ bằng vạch, không bằng số.** `-67` là đơn vị của người làm radio; bốn vạch cao
dần là thứ mọi người đã đọc được sẵn từ điện thoại. Ngưỡng chia vạch là chuyện **hiển thị**, không
phải ngưỡng nghiệp vụ, nên nó không sinh khoá nào cho §4.9. Mạng có khoá mang thêm hình ổ khoá. Số
dBm chỉ hiện ở trang thông tin, cho người đang dò chỗ đặt máy.

**Thứ tự như điện thoại.** Mạng đang nối đứng đầu, rồi các mạng đã lưu, rồi các mạng khác theo
cường độ sóng. Nhiều điểm phát cùng một tên gộp thành một dòng mang sóng mạnh nhất. Dòng cuối là
**Mạng đã lưu**, mở danh sách năm mạng máy đang nhớ.

**Mở lại màn là thấy ngay danh sách lần quét trước**, kèm một dòng nhỏ "Đang quét…" trong lúc lượt
mới chạy. Chỉ lần mở đầu tiên kể từ khởi động, khi chưa có lần quét nào, mới hiện "Đang tìm mạng…"
thay cho danh sách.

**Danh sách tự làm mới trong lúc đang mở, kể cả khi đang nối.** Màn này xin quét lại mỗi
`kRescanMs` (15 s) chừng nào nó còn hiện danh sách. Một lượt quét kéo radio khỏi kênh của nó
vài giây nên MQTT có thể chập chờn trong lúc ấy; chủ repo chốt 09/10 nhận cái giá đó, vì màn chỉ
mở khi có người đứng chỉnh mạng, và hàng đợi offline giữ mọi lượt chấm công (§6.2.6). Quét dừng
khi người dùng đang gõ mật khẩu, đang nối, hay đang xem trang thông tin.

**Danh sách không đổi chỗ dưới ngón tay.** Kết quả quét mới chỉ thay danh sách khi không có ngón
tay nào đang đặt trên màn và không có lượt nối nào đang chạy; mạng được chọn giữ theo **tên**, không
theo số dòng, nên một lượt quét tới giữa lúc gõ mật khẩu không đổi được mạng sẽ nối.

**Nhớ năm mạng** (`wifi/saved`, §6.2.1), mạng dùng gần nhất trước. Nối được một mạng thì nó lên đầu
danh sách; mạng thứ sáu, cũ nhất, rơi ra. Chạm một mạng đã lưu mà chưa nối là nối luôn, không hỏi
lại mật khẩu, và mật khẩu ấy không bao giờ rời `net_wifi` để làm việc đó (§4.5.4). Đến E13-T3, mật
khẩu nằm trong NVS chưa mã hoá như mọi bí mật khác của máy.

**Chỉ ghi NVS khi mạng thật sự trả lời.** `net_wifi_join` đặt cấu hình, gọi `esp_wifi_connect`,
chờ tới `WIFI_JOIN_WAIT_MS`, và **chỉ khi vào được** mới ghi mạng ấy vào danh sách. Ghi trước rồi
mới thử là cách một lỗi gõ mật khẩu khoá kiosk khỏi đúng cái mạng nó vẫn đang dùng được — sau lần
khởi động kế tiếp thì không còn đường nào vào nữa.

**Không nối được thì nói đúng lý do.** Lý do lấy từ sự kiện ngắt của radio: sai mật khẩu (xác thực
hỏng, bắt tay bốn bước hết giờ), không thấy mạng, hay hết giờ chờ. Ba câu khác nhau, vì "Sai mật
khẩu" cho một mạng ngoài tầm là bảo người ta gõ lại một mật khẩu vốn đúng.

**Tự nối lại mạng đã lưu mạnh nhất.** Lúc khởi động máy nối ngay mạng dùng gần nhất. Mất mạng thì
nó thử lại mạng ấy, giãn dần như trước; hỏng ba lần liền thì nó quét một lượt **không chặn**, bắt
kết quả trong sự kiện quét xong, và nối mạng đã lưu có sóng mạnh nhất đang nghe thấy. Quét không
chặn là bắt buộc: lần thử lại chạy trên bộ hẹn giờ của `esp_timer`, chặn ở đó vài giây là chặn mọi
bộ hẹn giờ khác của máy.

**Trang thông tin của một mạng.** Chạm mạng đang nối, hay một dòng trong **Mạng đã lưu**, mở trang
của mạng ấy: cường độ sóng (vạch kèm dBm), địa chỉ IP, kiểu bảo mật, và nút **Quên mạng**. Quên là
xoá mạng ấy khỏi danh sách cùng mật khẩu của nó, nên nó đi bằng hai lần chạm: lần đầu nút đổi thành
"Chạm lại để quên", chạm chỗ khác thì thôi. Quên mạng đang nối thì máy ngắt ngay, quét một lượt
không chặn và nối mạng đã lưu có sóng mạnh nhất đang nghe thấy; không còn mạng nào thì máy đứng ở
trạng thái chưa nối, chấm công vẫn ghi offline. Chủ repo chốt 09/10 cho quên cả mạng đang nối dù menu không khoá (§7.5): ai đứng trước máy
cũng làm được kiosk mất mạng tới khi có người gõ lại mật khẩu.

**Quét chạy ở `sync_task`, không ở `ui_task`.** `esp_wifi_scan_start(NULL, true)` chặn 2–4 giây
và thả link trong lúc quét; đặt nó trên task vẽ màn hình là **màn hình đứng hình** đúng lúc người
dùng vừa bấm. `ui_kiosk` chỉ giương cờ xin quét, xin nối, xin quên; `sync_task` làm rồi trả kết quả
về — cùng đường mà `People` đã dùng cho danh sách người.

**Hai kiểu struct cho một danh sách mạng, có chủ ý.** `net_wifi_ap_t` là của radio,
`ui_kiosk_ap_t` là của màn hình; tầng nối dây chuyển đổi. Cho `ui_kiosk` (L6) gọi thẳng
`net_wifi` (L3) thì màn hình biết về sóng radio, và §4.5.4 dựng ra để chặn đúng chuyện đó.

---

### 7.7 Phát hành và cập nhật — máy đưa bản lên, người chỉ bấm

**Người vận hành không gõ gì, chỉ bấm.** Không dán URL, không chọn loại, không gõ số phiên bản:
mọi thông tin của một bản đã nằm sẵn ở nơi làm ra nó, nên nơi làm ra nó là nơi đưa nó lên. Kiosk
đã tự tải, tự kiểm sha256 và tự lùi khi lỗi (E13-T1, E13-T2); phần này làm nốt nửa server.

**Ai đưa bản nào lên, và phiên bản lấy từ đâu:**

| Loại | Ai đưa lên | Khi nào | Phiên bản |
|---|---|---|---|
| `FIRMWARE` | CI, job `release` của `firmware.yml` | push vào `main` mang một `PROJECT_VER` server chưa có; `make release` tăng số, dựng ảnh như CI, commit và push | `PROJECT_VER`; server đối lại với `version` của `esp_app_desc_t` trong ảnh, ở offset `0x30` |
| `ASSETS` | chưa ai | — | kiosk chưa có đường cài: `ota_task` từ chối với `ASSETS has no path yet`, nên một bản assets lên server chỉ là một nút bấm lần nào cũng hỏng. Thêm vào job này cùng lúc `net_ota` có đường ấy |
| `MODELS` | máy train, bằng `make models-release`, sau khi khoá bộ model (§4.2) và chạy gói trên một kiosk ở bàn (`make pack PORT=`) | mỗi lần `models.bin` đổi | `img-<crc32 header>` — đúng chuỗi kiosk gửi trong heartbeat |

`MODELS` không đi qua CI vì trọng số không bao giờ vào git (CLAUDE.md §6): chỗ duy nhất có file là
máy vừa đóng gói nó, và nó đi đúng cửa CI dùng. Header ghi lúc đóng gói, nên đóng gói lại là ra một
bản mới dù model không đổi: `make models-release` đưa lên đúng `models.bin` mà `make pack` đã ghi
và kiosk ở bàn đã chạy, sau khi đối từng nhánh với lock. Nó ghi `minFwVersion` bằng `PROJECT_VER`,
nên máy chạy firmware cũ hơn từ chối lời mời thay vì cài một bộ nó không dựng nổi; nó liệt kê
firmware, model và model nhận diện từng máy đang chạy, đòi gõ `yes` khi bản đổi model nhận diện
(§7.5), và mở trình soạn ghi chú như `make release`. Lượt tải lên chạy trong container `api`
trên VPS, nên `RELEASE_PUBLISH_TOKEN` không rời máy chủ. Tăng `PROJECT_VER` là cách **duy nhất**
phát hành firmware: build lại cùng số không ra cùng byte, nên cùng số nghĩa là cùng bản, và lượt CI
chạy lại chỉ nhận về "đã có".

**`make release` là đường tăng số.** Nó hỏi phiên bản và lý do (thân commit, tiếng Anh); từ chối số
không đứng sau `PROJECT_VER`; mở trình soạn ghi chú; dựng ảnh như CI rồi kiểm ảnh mang đúng số ấy và
dựng `-O2` — ảnh `-Og` làm xé preview (`latency.md` §15); commit, hỏi trước khi push vì push `main` là
deploy, theo lượt CI tới cuối, đọc lại server để chắc bản đã lên, rồi để lại ghi chú. `DRY=1` chạy
hết các phép kiểm rồi trả mọi thứ về như cũ; `make release-notes VER=` viết lại ghi chú của một bản
firmware đã lên. `make release-status` đọc lại cả chuỗi chỉ bằng `SELECT`: lượt CI, bản mới nhất mỗi
loại, máy nào đang chạy gì, lời mời gần nhất và các báo cáo `OTA_FAILED`/`OTA_ROLLED_BACK` bảy ngày qua.

**Mỗi bản có ghi chú như bản cập nhật của một app, bằng hai thứ tiếng.** Người phát hành viết vài
gạch đầu dòng cho người dùng — cái gì mới, cái gì nhanh hơn, lỗi nào hết — một bản tiếng Việt
(`notesVi`) và một bản tiếng Anh (`notesEn`), và dashboard hiện bản đúng ngôn ngữ người xem chọn ở
Cài đặt. Commit không chép vào đó, vì commit viết cho người đọc code: trình soạn mở sẵn khung hai mục
cùng các commit kể từ bản trước (với model, các commit đã đổi lock) làm gợi ý, và dòng gợi ý bị bỏ khi
lưu; phần gợi ý chỉ chuẩn khi commit chuẩn, nên hook `commit-msg` kiểm khuôn của CLAUDE.md §5 (§4).
Server nhận ghi chú và `requiresModels` qua `PUT /releases/details` cùng `RELEASE_PUBLISH_TOKEN`, ghi
được cả cho bản đã lên từ trước. GitHub Releases giữ cùng hai bản ghi chú dưới tag `firmware-vX.Y.Z`, gắn vào commit đặt
`PROJECT_VER` ấy, hay `models-vN`, N tăng dần, gắn vào commit mang lock của gói, cộng một link so sánh
commit cho người làm kỹ thuật. Không đính file vì repo công khai: ảnh firmware mang token bootstrap
của lô (§4.9) và trọng số recog chỉ dùng cho nghiên cứu (§1.1); file chỉ nằm ở bucket `releases` của
MinIO và máy train. Không tag nào được gắn *Latest*: link tải app Android mặc định là tệp của bản phát hành mới
nhất (§9.21.7).

**Cửa đưa bản lên: `POST /releases`.** Thân là file thô, `target` và `version` đi trong query, và
`Authorization` mang `RELEASE_PUBLISH_TOKEN` — token riêng của bên phát hành, không phải tài khoản
người, vì người không bao giờ đi cửa này. Server băm sha256 và đếm byte **trong lúc** đọc thân vào bộ
nhớ, từ chối file quá `OTA_MAX_BYTES`, rồi mới ghi một object vào bucket `releases`. Nó chỉ đối
chiếu những gì đọc được mà không phải chép layout của repo: header ảnh app là định dạng chuẩn của
ESP-IDF nên firmware được đối số phiên bản. Với model, server đọc đúng một thứ trong header
`MDLS`: sha256 của nhánh `recog`, để biết bản ấy có đổi không gian embedding không (§7.5), và từ
chối file model thiếu nhánh ấy (`RELEASE_NOT_MODELS_IMAGE`). Vị trí các trường ấy vì thế có hai
bản — `storage_format.h` và `models.service.ts` — và e2e phát hành dựng header theo đúng bố cục
của firmware để hai bản không lệch; còn lại model và assets tin phiên bản của bên đưa lên, và
kiosk kiểm lại magic, crc, sha256 sau khi tải. `(target, version)` đã có thì trả bản đang có, không ghi đè. Giữ file của
năm bản mới nhất mỗi loại; bản cũ hơn giữ dòng làm lịch sử nhưng không mời được nữa.

**Server không bao giờ tự tải URL.** Đường khai bản bằng URL bị bỏ, và cùng với nó là đường SSRF
của §7.2. File đến bằng thân request từ bên có token, không đến bằng một địa chỉ ai đó dán vào.

**Cửa kiosk tải về: `GET /releases/:id/image?device=…&exp=…&sig=…`.** Mỗi lời mời mang một link
ký riêng cho đúng máy ấy, hết hạn sau `RELEASE_LINK_HOURS` (24), HMAC-SHA256 bằng khoá dẫn xuất từ
`JWT_DEVICE_SECRET` cho riêng việc này. Không phục vụ công khai vì ảnh firmware mang token bootstrap
của lô (§4.9). Ký vào URL chứ không đòi header, vì bản đang chạy ngoài hiện trường chỉ biết GET một
URL — đòi header là máy cũ không bao giờ lên được bản mới. Máy phải còn `APPROVED` lúc tải. Trả
thẳng file, không redirect: `net_ota` tự mở kết nối và không theo redirect, nên file không thể nằm
trên GitHub Releases, nơi mọi link tải là một cú 302.

**Kiosk chỉ tải từ đúng gốc API của nó.** Trước khi mở kết nối, `net_ota` so link với địa chỉ API
máy biên dịch sẵn (`NET_PROVISION_API_URL`, §7.3): cùng scheme, host và cổng, không có phần
`người@`, đường bắt đầu bằng `/releases/`. Lệch là từ chối, kèm `OTA_FAILED`. Thiếu phép so ấy thì
ai đặt được một lời mời lên `down/ota` là chỉ được máy tới bất kỳ host nào có cert công khai, và
sha256 đi cùng chính lời mời ấy nên không chặn được gì. `main` đưa địa chỉ ấy cho `net_ota` như
một tham số, vì hai component cùng tầng không gọi nhau (§4.5.4).

**Người thấy bản mới mà không phải đi tìm, và cập nhật bằng một nút.** Trang *Kiosk* so `fwVersion`
và `modelVersion` của từng máy (heartbeat ghi) với bản mới nhất của mỗi loại. Firmware so theo
`major.minor.patch`; model so theo chuỗi, khác là cũ. Firmware và model vẫn là hai bản riêng trên
server — hai phân vùng, hai nhịp ra bản, A/B và lùi riêng — nhưng người dùng chỉ thấy một bản cập nhật:
máy chậm bất kỳ phần nào mang huy hiệu "Có bản cập nhật", máy đang cập nhật mang "Đang cập nhật…",
trang một máy có đúng một nút **Cập nhật**, và đầu trang *Kiosk* có **Cập nhật tất cả (n)** với n đếm
máy chậm ít nhất một phần và chưa đang cập nhật. Hộp *Có gì mới* gộp ghi chú của cả hai phần. Không
ai phải mở trang để biết có bản mới: bản nào lên server mà còn máy đã duyệt chạy bản cũ hơn thì mỗi
`ADMIN` có một việc `RELEASE_AVAILABLE`, đóng khi cả đội đã lên (§9.21.4).

**Firmware và model ràng buộc nhau bằng hai lời khai, và server suy ra thứ tự từ đó:**

| Quan hệ | Ai khai | Server làm gì |
|---|---|---|
| Gói model cần firmware từ X trở lên | `minFwVersion` của gói, **bắt buộc**: thiếu thì `POST /releases` từ chối (`RELEASE_MIN_FW_REQUIRED`); `make models-release` ghi bằng `PROJECT_VER` | máy firmware cũ hơn X cài firmware trước. Chưa có bản firmware nào từ X trở lên thì `POST /releases` từ chối chính gói ấy (`RELEASE_FIRMWARE_MISSING`), nên nút Cập nhật không bao giờ gặp một gói không có thứ tự cài |
| Bản firmware cần gói model R trở lên | `requiresModels` của bản firmware, tuỳ chọn: `make release REQUIRES_MODELS=img-…`; R phải là gói đã lên | máy đang chạy gói cũ hơn R cài gói model mới nhất trước, rồi mới tới firmware |
| Bản firmware chỉ thêm tính năng | để trống `requiresModels` | firmware đi một mình; có gói model mới thì đi sau |
| Khoá chéo: firmware cần R mà R cần chính firmware ấy hay mới hơn | **cấm**: `PUT /releases/details` từ chối `RELEASE_LOCKSTEP`, vì không thứ tự nào cài được cặp ấy | — |

Gói "cũ hơn" so theo lúc lên server, vì tên `img-…` không xếp được. Firmware luôn phải chạy được mọi
gói model nó không khai là cần; bản nào lỡ không chạy được thì chính lượt chạy thử của nó tự lùi.

Một lần bấm, server lo thứ tự theo bảng trên. Nó tìm **đường ngắn nhất** qua các bản còn file trên
server, từ thứ máy đang chạy tới bản mới nhất của cả hai loại, sao cho mỗi bước thoả lời khai của nó
đúng lúc cài; hai đường dài bằng nhau thì đường mở bằng firmware thắng. Đường thường chỉ một hay hai
bước, nhưng máy tụt nhiều nấc có thể phải qua một bản trung gian, không phải bản mới nhất loại ấy: máy
0.9.9 đi 0.9.10 → img-x → 0.9.11 khi img-x cần 0.9.10 và 0.9.11 cần img-x. Server mời bước đầu, rồi
ghi lên máy lúc bấm (`otaPressedAt`), người bấm (`otaPressedById`) và bước kế nếu còn
(`otaNextReleaseId`); lần bấm chỉ một bước cũng ghi hai thứ đầu. Mỗi heartbeat, server xét lời mời
đang chạy. Bước ấy **Đã lên** (firmware không còn chạy thử, model đã nằm trong heartbeat) thì server
tìm lại đường từ thứ máy đang chạy và mời bước kế, nên lời khai của mỗi bước luôn được thoả; hết bước
thì lần bấm xong, server xoá dấu lần bấm và báo người bấm bằng tin `UPDATE_FINISHED` (§9.21.4). Bước
ấy **bị quay về**, **lỗi**, **bị ngắt** hay **hết hạn** thì phần còn lại bị bỏ, nút hiện lại, và việc
`KIOSK_ALERT` đã báo mọi `ADMIN`. Lần tìm lại chỉ xét các bản đã có lúc bấm: bản lên giữa chừng đợi
lần bấm sau, nên không gói đổi model nhận diện nào tự cài khi chưa ai xác nhận. Không đường nào tới được, vì bản trung gian đã bị
dọn file, thì lần bấm bị từ chối với `RELEASE_UNREACHABLE`. Máy đang chạy thử firmware không nhận lời
mời nào, nên lần bấm trả `OTA_IN_PROGRESS` và *Cập nhật tất cả* đếm máy ấy là đang cập nhật. Máy còn
giữ bước kế, khi bước đang chạy đang chạy thử hay đã lên, cũng tính là đang cập nhật: *Cập nhật tất cả*
không đếm nó và không mời chồng giữa hai bước. Lần bấm có bước đổi model nhận diện của máy, xét trên
mọi bước của đường, cần xác nhận lấy mặt lại (§7.5), bấm cho cả đội hay cho một máy cũng vậy; thiếu
xác nhận thì server trả `RELEASE_CHANGES_RECOGNITION`. Trang một máy có một dòng trạng thái suy ra từ
ba nguồn đã có, kèm bước kế tiếp nếu còn:

| Trạng thái | Khi nào — xét từ trên xuống, dòng đầu khớp là đáp án |
|---|---|
| Đã lên | heartbeat báo đúng bản đã mời và `onTrial` tắt: bản ấy đã tự xác nhận |
| Đang chạy thử | heartbeat báo đúng bản đã mời mà `onTrial` còn bật: một lần khởi động lại bất kỳ lúc này vẫn quay về bản cũ |
| Bị quay về bản cũ | có sự kiện `OTA_ROLLED_BACK` sau lúc mời: bản mới hỏng trong lúc chạy thử và bootloader đã quay về |
| Lỗi: *lý do máy gửi* | có sự kiện `OTA_FAILED` sau lúc mời |
| Bị ngắt giữa chừng | máy khởi động lại **sau** lúc mời mà vẫn chạy bản cũ và không báo gì: mất điện lúc tải. Lúc khởi động đọc từ heartbeat: lúc nhận trừ `uptimeSeconds` |
| Lời mời hết hạn | quá `RELEASE_LINK_HOURS` mà máy chưa lên — link tải đã chết |
| Đang chờ máy | còn lại |

Thiếu các dòng giữa thì một lần mất điện lúc tải để trang đứng mãi ở "đang chờ máy", và một bản hỏng
lúc chạy thử trông y như mất điện nên bị mời lại. Hai sự kiện `OTA_FAILED` và `OTA_ROLLED_BACK`
**không đi qua bộ lọc 60 s** của lỗi thiết bị: bấm lại rồi hỏng lại trong một phút là lần hỏng thứ
hai, không phải bản sao của lần đầu. Chúng mang mã bản trong `cmdId`, và server so theo lúc nó nhận
chứ không theo đồng hồ của máy; `otaOfferedAt` ghi **trước** khi gửi lời mời.

**Không mời máy đang offline.** Lời mời đi QoS 1 không giữ lại, và kiosk nối broker bằng phiên
sạch, nên máy offline lúc ấy không bao giờ nhận được nó. Server trả **409** `DEVICE_OFFLINE`, *Cập
nhật tất cả* bỏ qua và đếm riêng máy offline, và nút trên trang một máy khoá kèm chữ "Máy đang
offline".

**Một lời mời đang chạy thì không mời chồng lên.** Máy chỉ có một `ota_task` và bỏ qua lời mời tới
trong lúc đang tải, còn `Device` chỉ giữ lời mời gần nhất, nên mời chồng chỉ làm mất dấu lần đang
chạy. Trong `OTA_BUSY_MINUTES` (10) phút đầu của một lời mời còn "đang chờ máy", server trả **409**
`OTA_IN_PROGRESS` cho mọi lời mời mới tới máy ấy, bất kể bản nào, và *Cập nhật tất cả* bỏ qua máy
ấy rồi đếm riêng. Khoá ở server chứ không chỉ ở nút, vì hai tab hay hai ADMIN cùng bấm được.
Trạng thái trả kèm `busyUntil`, nên trang không chép lại con số: nút thành "Đang cập nhật…" và
khoá; dòng trạng thái nói máy đang tải rồi tự khởi động lại, kèm số giây đã chờ, và nói **tạm
offline là bình thường**, vì `ota_task` đóng MQTT suốt lúc tải. Trang hỏi lại mỗi 5 s; rời "đang
chờ máy" thì nó đọc lại bản máy đang chạy và huy hiệu, không cần tải lại trang. Đo 25/09: trọn vòng
69 s, nên 10 phút là gần chín lần. Quá hạn ấy mà vẫn "đang chờ máy" thì máy gần như chắc đã lỡ lời
mời, thường vì offline lúc được mời, và nút thành **Mời lại**. Lỗi, bị ngắt và hết hạn để nút hiện
ngay. Mỗi lần bấm là một link mới.

**Mất điện hay mất mạng giữa chừng không làm hỏng máy.** Ảnh ghi vào ngăn *không* chạy, và ngăn
khởi động chỉ đổi khi sha256 khớp (E13-T1). Bản mới khởi động ở chế độ chạy thử: nó chỉ tự xác
nhận sau `OTA_SETTLE_MS` (30 s) và khi nhận diện đã sẵn sàng; tắt ngang hay treo trước lúc ấy là
bootloader quay về bản cũ. Model đi đúng hình ấy qua `models_0`/`models_1` và `model/active_slot`
(E13-T2), nhưng **dựng được đồ thị chưa đủ để giữ**: một bộ model chỉ được giữ khi `svc_vision`
đã lên với đủ ba nhánh và một lượt suy luận thử trên khung tĩnh ra đúng kích thước đầu ra của từng
nhánh; thiếu nhánh hay ra sai là quay về ngăn cũ. Bản firmware còn đang chạy thử thì từ chối lời mời
`MODELS` (`FIRMWARE_ON_TRIAL`): khởi động lại để thử model cũng là khởi động lại một firmware chưa xác
nhận, và bootloader sẽ quay firmware về mà không ai hay.

**Kiosk nói cho người đứng trước nó, bằng cả màn hình.** Lời mời qua được các phép kiểm trước khi
tải — loại có đường cài, firmware không đang chạy thử, bản kê khai đúng, link đúng gốc — thì
`ota_task` giương `OTA_RUNNING`, và màn **Cập nhật** phủ kín LCD: phiên bản đang lên, một thanh
tiến trình và một dòng pha — *Đang kết nối*, *Đang tải x%*, *Đang kiểm tra*, *Đang khởi động lại*.
Phần trăm lấy từ số byte `net_ota` đã nhận và đếm lại từ 0 ở mỗi lần tải; pha lấy từ `net_ota`, vì
xoá flash và kiểm sha256 mất vài giây mà không nhận byte nào. Màn đổi trên `ui_task`, còn các task
khác chỉ ghi trạng thái. Lời mời bị từ chối ở các phép kiểm trước khi tải **không phủ màn**: chỉ sự
kiện `OTA_FAILED` đi lên kèm lý do, trang *Kiosk* hiện nó ở dòng *Lỗi*, và người đứng trước máy
không mất lượt chấm nào cho một bản máy không bao giờ tải.

- **Màn sáng lên.** Nó là màn phủ kín nên là nguồn đánh thức số 4 của §5.4, và `rest_level()` đọc
  thẳng trạng thái cập nhật: panel đang nghỉ không vẽ được lần nào, nên chờ một lần vẽ để biết màn
  đã bị phủ là chờ mãi.
- **Chấm công tạm dừng.** `ai_task` bỏ `svc_vision_step` như lúc nghỉ; không mở cửa, không phát
  tiếng. Người đứng trước máy thấy máy đang bận thay vì một khung ngắm không ai trả lời. Một lượt
  lấy mẫu đăng ký đang dở bị huỷ, và màn ghi rõ là huỷ vì cập nhật.
- **Lỗi thì nói lỗi.** Tải hỏng thì màn chuyển sang *Cập nhật không thành công* kèm lý do theo mã —
  mất mạng giữa chừng, sai sha256, server từ chối link, ảnh lớn hơn ngăn — đứng 10 s rồi trả máy về
  chấm công.
- **Không ai vẽ đè.** Thành công thì màn đứng ở *Đang khởi động lại* tới `esp_restart()`; lượt làm
  mới của `attend_task` chỉ cập nhật phần trăm khi pha còn là *Đang tải*.
- **Lên xong thì nói đã lên.** Trước `esp_restart()` `ota_task` ghi phiên bản đang lên vào
  `sys/ota_to`; bản mới khởi động xong mà đúng phiên bản ấy thì hiện "Đã cập nhật lên x.y.z" 10 s
  trên màn quét rồi xoá dấu, còn khởi động lên bản khác là bootloader đã quay về và dấu ấy thành
  báo cáo `OTA_ROLLED_BACK`.

Một bản chỉ hiện được màn này từ lần cập nhật **sau** lần đưa nó lên máy: lần tải ấy vẫn chạy bằng
code bản cũ.

Lời mời là đúng bản kê khai `ota_manifest.schema.json` qua `down/ota`. Máy **tải ngay** khi nhận,
khởi động lại khi xong, và lượt chấm công trong lúc ấy vẫn ghi offline (§6.2.6) — nên nút ghi rõ
"máy khởi động lại". Máy không tự so phiên bản, nên server không mời một bản máy đang chạy. Chỉ
ADMIN mời được, máy chưa duyệt hay đã thu hồi thì không mời, và mỗi lời mời ghi audit. `Device` giữ lời mời
gần nhất (`otaReleaseId`, `otaOfferedAt`) và lúc khởi động gần nhất (`bootedAt`), vì trạng
thái chỉ hỏi về lời mời gần nhất.

**CI cần hai secret và một biến, và thiếu thì bỏ qua chứ không đỏ:** `RELEASE_PUBLISH_TOKEN` (bằng
giá trị trong `.env` của VPS), `DEVICE_BOOTSTRAP_TOKEN` (ghi vào `sdkconfig.secrets` lúc build,
bằng giá trị `api` giữ), và biến `API_URL`. **Ảnh phát cho đội dựng theo `prod`**: máy ngoài hiện
trường không mở console ghi NVS cho ai cắm cáp USB (§6.2.1), và RAM nội lấy lại 8 KB ngăn xếp REPL
(§6.4). Biến `FLEET_PROFILE` của repo đè được profile ấy khi cần một bản chẩn đoán; workflow và
`make fw-fleet` cùng lấy `prod` khi biến trống. Ảnh `prod` dựng với `partitions.prod.csv` (thêm
`nvs_keys`, coredump 64 KB), nhưng OTA chỉ thay app: máy đang chạy giữ bảng cũ, và app chạy đúng
trên đó vì mọi phân vùng nó mở cùng tên, cùng chỗ, còn `nvs_keys` chỉ cần khi bật mã hoá NVS
(E13-T3). **Bản phát cho đội, profile nào cũng vậy, khởi động lại khi panic** và coi task watchdog là panic:
cách lùi về bản cũ của bootloader chỉ chạy khi máy khởi động lại, còn `dev` dừng trong gdbstub
để ai đó cắm cáp, nên một bản phát hỏng sẽ đứng im tới khi có người rút điện. Lớp ấy nằm ở
`sdkconfig.fleet`, chỉ lượt build phát hành ghép thêm; bàn thử vẫn giữ gdbstub.

---

### 7.8 Giọng đọc tên — máy có GPU sinh, máy chủ giữ, kiosk tải về

**Kiosk chào người vừa chấm công bằng tên của họ.** Lượt mở cửa của một nhân viên đã có giọng đọc tên
thì máy nói "Xin chào" rồi đọc tên ấy, cùng một giọng với các câu nhắc của §6.2.8; người chưa có thì
máy nói "Xin cảm ơn" như mọi khi. Tên được đọc bằng chính model TTS của §6.2.8, nên không có bản ghi
giọng người thật nào trong hệ thống.

**Ba nơi, ba việc, không nơi nào làm việc của nơi khác.**

| Nơi | Việc | Không làm |
|---|---|---|
| Máy có GPU, container của `voice/` (`make voice-worker-up`) | xin việc, sinh clip, tự nghe lại, nộp hoặc báo hỏng | không giữ danh sách nào, không nói chuyện với kiosk |
| Máy chủ, phân hệ `voices` của `api` | biết ai cần giọng, giữ clip, báo kiosk | không chạy model |
| Kiosk: `svc_voice` trên `ota_task`, `audio_task` | tải clip của người nó đang giữ, xoá clip của người đã rời, ghép câu lúc mở cửa | không sinh giọng, không đổi tên |

**Worker gọi ra, máy chủ không bao giờ gọi vào.** VPS 1 vCPU 2 GB không chạy nổi OmniVoice, và nó đã
sập ở 20 phiên khi đo tải (§9.22.5, `docs/measurements/notifications.md`). Worker chạy trên một máy có
GPU, hỏi `api` qua HTTPS như mọi trình duyệt, nên máy ấy không mở cổng, không cần IP cố định hay VPN.
Worker tắt thì việc nằm chờ trên máy chủ và chạy bù khi worker bật lại; chấm công, tính lương và mọi
thứ khác không phụ thuộc nó.

**Việc phải làm suy ra từ dữ liệu, không từ sự kiện.** Một người cần giọng khi họ đang ở trên ít nhất
một kiosk đã duyệt (`DeviceEnrollment` khác `REVOKED`) mà chưa có clip của đúng tên hiện tại, so sau
khi chuẩn hoá NFC. Không đường ghi nào xếp việc: `POST /voices/claim` tự tìm người kế tiếp bằng một
truy vấn. Thêm một người vào kiosk là người ấy vào hàng; đổi tên là clip cũ thôi khớp và người ấy vào
hàng lại; người rời mọi kiosk thì ra khỏi hàng. Không ai phải nhớ gọi một hàm xếp việc ở chỗ đổi tên,
nhập Excel hay thêm người vào máy.

**Clip chỉ sống khi người ấy còn ở trên một kiosk.** `VoicesService.sweep()` xoá dòng `EmployeeVoice`
và object của mọi người không còn ở trên kiosk đã duyệt nào. Nó chạy ở mỗi lần xin việc, và ngay sau
mỗi lần xoá sinh trắc (nghỉ việc, rút đồng ý, §9.19) hay gỡ người khỏi một kiosk, nên clip của người
đã nghỉ không nằm lại chờ worker bật. Người quay lại thì vào hàng như người mới; sinh lại mất vài giây.

**Một lần xin việc là một hợp đồng có hạn.** Claim ghi lên dòng `EmployeeVoice` một mã claim (uuid),
tên được giao và giờ claim. Lần nộp phải mang đúng mã ấy và tên được giao phải còn là tên hiện tại,
nên clip sinh cho tên cũ sau khi tên đã đổi bị từ chối `VOICE_CLAIM_STALE`. Claim quá 10 phút
(`VOICE_CLAIM_LEASE_MS` của `voices.service.ts`, thoả thuận giữa máy chủ và worker chứ không phải
ngưỡng nghiệp vụ) thì người ấy được xin lại, nên một worker chết giữa chừng không giữ việc mãi. Sinh
hỏng 3 lần cho cùng một tên thì dòng ấy là `FAILED` và không được xin lại cho tới khi tên đổi.

**Worker chỉ nộp clip mà chính nó nghe ra đúng.** Mỗi việc sinh tối đa 4 bản (seed 0–3), độ dài đặt
theo cách của §6.2.8: 0,28 s mỗi âm tiết cộng 0,15 s. Người nghe lại là Zipformer transducer 30M tiếng
Việt (`sherpa-onnx-zipformer-vi-30M-int8-2026-02-09`, sherpa-onnx 2.0.3, int8, 4 luồng CPU), đúng gói
và đúng sha256 từng file mà dịch vụ `asr` của esp-sr ghim; lần đầu worker tải gói về volume cache, lệch
sha256 là dừng. Worker giữ bản có seed nhỏ nhất mà Zipformer nghe ra khớp từng chữ sau khi bỏ dấu câu
và chữ hoa. Đo 09/12 (`docs/measurements/voice.md`): trên đúng 18 bản PhoWhisper-large đã nghe,
Zipformer ra cùng phán quyết từng bản, 16 bản khớp, hai bản lệch là seed 1 của "Lê Hùng" ở cả tên trơn
lẫn câu kèm "Xin chào", nghe ra "Lê Hồng", đúng loại lỗi bước này có mặt để bắt. Mỗi bản nghe mất
13–30 ms, nạp model 0,7 s, và không tốn bộ nhớ GPU, nên OmniVoice giữ trọn 4 GB của RTX 3050 Laptop.
Sinh một bản mất 1,1–2,2 s. Giấy phép của Zipformer là CC BY-NC-ND 4.0: đủ cho một đồ án phi thương
mại, đem bán thì phải thay người nghe. Clip chỉ chứa tên; "Xin chào" là một clip cố định trong
partition `assets` (§6.2.8).

**Clip là WAV PCM 16 kHz, 16-bit, mono, đỉnh nửa thang**, như mọi clip của §6.2.8, đi qua đúng phép
`shaped()` của `gen_voice.py`. Tên 2–4 âm tiết dài 0,58–1,05 s, nặng 18,6–33,6 KB. Máy chủ từ chối
clip sai định dạng hay vượt 128 KiB (`VOICE_CLIP_INVALID`); 128 KiB là `STORAGE_SOUND_CAP_BYTES` của
firmware, bản thứ hai ở `voices.service.ts` (§4.9).

**Clip nằm trong MinIO, Postgres chỉ giữ sổ.** Object ở bucket `voices` của MinIO trong stack (§4.8),
khoá `<employeeId>/<sha256>.wav`; dòng `EmployeeVoice` giữ tên, trạng thái, sha256 và cỡ. Kiosk không
nói chuyện với MinIO: `api` đọc object rồi trả qua `GET /devices/me/voices/:employeeId`, nên MinIO vẫn
chỉ nghe trong mạng nội bộ. Nộp clip mới cho cùng người thì object cũ bị xoá. Clip sinh lại được, nên
MinIO không vào bản sao lưu đêm của §9.22.2: object mất thì lần kiosk xin nó, `api` đưa dòng ấy về
`PENDING` và trả 404, rồi worker sinh lại. `api` vào MinIO bằng `MINIO_URL`, `MINIO_ACCESS_KEY`,
`MINIO_SECRET_KEY` (§4.9), thiếu một biến là `api` dừng lúc boot.

**Kiosk hội tụ về danh sách của máy chủ.** `GET /devices/me/voices` trả `{employeeId, sha256, bytes}`
của mọi người kiosk ấy đang giữ mà đã có clip. `svc_voice_sync()` so danh sách ấy với các file
`/lfs/voice/<employeeId>_<16 hex đầu của sha256>.wav`: thiếu hay khác băm thì tải
`GET /devices/me/voices/:employeeId`, kiểm sha256 rồi ghi qua `sys_storage`; file của người không còn
trong danh sách thì xoá. Cả hai đường dùng vé máy của §7.3 và chỉ trả clip của người đang ở trên chính
kiosk hỏi; người khác trả 404, như mọi đường đọc theo phạm vi (§9.4).

**Bốn thứ đánh thức một lượt đồng bộ**, chạy trên `ota_task`, task đã giữ phiên HTTPS của máy (§5.2):
1. mỗi lần broker kết nối lại, kể cả lần đầu sau khởi động: máy vừa mất mạng có thể đã lỡ một lệnh;
2. lệnh `SYNC_VOICES`, máy chủ gửi tới mọi kiosk đang giữ người ấy khi một clip vừa nộp xong và khi
   tên của họ đổi (sửa hồ sơ hay nhập Excel), nên clip tên cũ rời máy sau vài giây dù worker đang tắt;
3. 30 s sau lệnh roster cuối cùng máy áp dụng xong, loại nào cũng tính (§7.5): `UPSERT` đưa sang
   máy này một người có thể đã có clip từ trước, nên nó cũng cần một lượt;
4. mỗi giờ một lần, lưới đỡ cho lệnh rơi lúc máy mất mạng.

**Một lượt nhường lõi 0.** Mỗi GET là một lần bắt tay TLS, ECC tính bằng phần mềm trên lõi 0 cùng
camera và LCD; bốn lần liền nhau lúc máy vừa lên đã bỏ đói IDLE0 quá 5 s, và bản fleet, nơi watchdog
làm máy reset, quay về bản cũ (`docs/measurements/voice.md` §5). Nên lượt đầu chỉ chạy khi bản đang
chạy đã ký nhận slot (§7.7) và máy đã lên 60 s, và `svc_voice` nghỉ 1 s sau mỗi GET. Chừng ấy chưa đủ: một
lần bắt tay khi lõi 0 bận vẫn dài quá 5 s, và 0.9.16 reset theo watchdog sau mỗi lượt đầu (§5 của sổ đo). Nên
`ota_task` hạ xuống ưu tiên của IDLE suốt lượt đồng bộ rồi trả lại: FreeRTOS chia lượt cho các task cùng
ưu tiên, IDLE0 luôn được chạy, lượt đồng bộ chỉ chậm hơn.

Một lượt đồng bộ chỉ so hai danh sách, nên chạy thừa không hại gì. Firmware cũ không biết
`SYNC_VOICES`: bộ giải mã sinh từ hợp đồng từ chối giá trị lạ, lệnh không được trả lời và hết hạn
theo `DEVICE_COMMAND_TTL_SECONDS`, máy vẫn nói "Xin cảm ơn".

**Clip tên là bộ đệm tải lại được, nên nó nhường chỗ.** Thư mục `voice/` có ngân sách
`STORAGE_VOICE_CAP_BYTES` 1 MiB, khoảng 35 tên cỡ 30 KB; tới trần thì clip mới không được ghi và người
ấy nghe "Xin cảm ơn". Ghi log chấm công hụt chỗ thì `sys_storage` xoá sạch `voice/` rồi ghi lại: một
lượt chấm công không bao giờ mất vì một clip tên, và lượt đồng bộ sau tải lại những gì còn vừa.

**Giới hạn ấy là của flash.** Clip nằm trong phân vùng `storage` 4 MB của flash, chung với bảng mặt
(tới 576 KB, gấp đôi lúc ghi 2 pha, §6.2.4) và log chấm công offline; mạch chưa có khe thẻ nhớ. Kiosk
lưu hết những clip còn vừa 1 MiB, theo thứ tự danh sách của máy chủ; người ngoài phần ấy nghe "Xin cảm
ơn". Có thẻ nhớ thì `voice/` chuyển sang thẻ và trần này không còn.

**Câu nói ghép trong PSRAM, phát trong một lần bật amp.** `q_audio` chở cặp `(app_sound_t,
employeeId)`. Với `APP_SOUND_OK` mang mã người, khi bộ ngôn ngữ đang nạp có `hello` và flash có clip
tên, và với `APP_SOUND_SAVED` cũng vậy nhưng câu mở là `added`, `audio_task` ghép câu trong vùng PSRAM `STORAGE_VOICE_SENTENCE_BYTES` (192 KiB, cấp một lần lúc
lên) và phát cả câu một lần: hai lần phát liền nhau là hai lần bật tắt amp, và khoảng hở giữa chúng
nghe như máy vấp. Mỗi clip của §6.2.8 có 30 ms lặng đầu và 120 ms đuôi cho chính nó; ghép nguyên hai
clip thì chỗ nối lặng hơn 200 ms và nghe khựng. Nên `audio_task` cắt "Xin chào" ở 40 ms sau mẫu cuối
còn trên −40 dB so với đỉnh, cắt tên ở 10 ms trước mẫu đầu như thế, và nối bằng 60 ms lặng: chỗ nối
còn khoảng 110 ms, như một dấu phẩy khi nói. `hello` đọc là "Xin chào," cho giọng còn ngân chứ không
hạ như cuối câu. Thiếu một trong hai thì phát `thanks` như §6.2.8. Màn tiếng Anh nói "Hello" rồi đọc
tên bằng giọng Việt. 🔬 Thời gian đọc một clip tên từ LittleFS chưa đo; nó
xảy ra trên `audio_task`, sau khi cửa đã mở.

**Bàn giấy thấy giọng của từng người.** Thẻ kiosk trên hồ sơ nhân viên hỏi `GET /voices/employees/:employeeId`
(ADMIN, HR, trong phạm vi người xem) và hiện: đang chờ đọc, đang đọc (worker giữ claim chưa quá hạn), sẵn sàng
kèm độ dài clip, hay không đọc được kèm lời dặn sửa cách viết tên. `api` nhớ lần cuối worker xin việc; quá 30 s
thì thẻ báo máy đọc tên đang tắt. Trong lúc chờ hay đang đọc, thẻ tự hỏi lại 4 s một lần.

**Hai thứ bí mật, hai phạm vi.** Worker gửi `VOICE_WORKER_TOKEN`, so bằng băm và so thời gian không
đổi như `RELEASE_PUBLISH_TOKEN` (§7.7). `api` không có biến ấy thì ba đường của worker trả 403
`VOICE_WORKER_OFF`, phần còn lại chạy như thường. Token chỉ mở được ba việc: xin việc, nộp, báo hỏng;
câu trả lời của claim chỉ có mã nhân viên và tên. Kiosk dùng vé của chính nó.

**Worker là container của `voice/`, chạy nền trên máy có GPU.** `make voice-worker-up` dựng image từ
`voice/Dockerfile` rồi chạy nó bằng `voice/docker-compose.yml`:
- môi trường cài từ `voice/uv.lock`, đúng phiên bản của môi trường OmniVoice mà các câu nhắc của
  §6.2.8 sinh ra, thêm sherpa-onnx;
- GPU qua runtime `nvidia` của Docker, `restart: unless-stopped` nên worker lên lại cùng Docker;
- `VOICE_API_URL` và `VOICE_WORKER_TOKEN` lấy từ `voice/.env` (❌ gitignore, mẫu ở `voice/.env.example`);
- model OmniVoice và Zipformer nằm trong hai volume, chỉ tải một lần.

`make voice-worker-logs` xem log, `make voice-worker-down` dừng. `make fw-voices` chạy đúng image ấy để
sinh câu nhắc, nên câu nhắc, "Xin chào" và tên ra từ cùng một môi trường.

## 8. Thứ tự thực hiện

Backlog đầy đủ ở **`docs/TASKS.md`**: 27 epic, hơn 400 task, mỗi task có điều kiện "xong khi" đo được và task chặn nó.

Đường đi lớn: nền repo → `ml/core` → dữ liệu → **detection** → recognition → anti-spoof → firmware nền → nạp và đo trên board → vòng tối ưu nếu cần → UI và chấm công → backend → frontend → bảo mật và OTA → báo cáo.

**Detection làm trước trong ba nhánh.** Hai lý do: nó là cổng của cả pipeline (không có mặt thì hai nhánh sau không chạy), và landmark của nó quyết định cách align ảnh đưa vào recognition. Train recognition trước rồi mới có detector thật thì ảnh align lúc train khác ảnh align lúc chạy — sai lệch train/serve, và là loại lỗi rất khó truy.

Firmware nền chạy song song với ba nhánh model, không phải đợi.

---

## 9. Quản trị nhân sự — từ bảng chấm công thành hệ HR

### 9.1 Ranh giới: cái gì thuộc phần này, cái gì không

Phần §1–§8 dựng một **thiết bị chấm công** và một bảng điều khiển cho nó. Phần này dựng thứ
dùng dữ liệu ấy: hồ sơ nhân sự, nghỉ phép, lương, và cổng cho chính người lao động. Ranh giới
đặt ở đúng một chỗ: **kiosk không biết gì về lương**. Nó gửi lượt chấm công và nhận danh sách
người cần nhận diện, hết. Mọi thứ trong §9 sống ở server.

Lý do không chỉ là gọn: firmware đi qua OTA và một board ngoài hiện trường có thể chạy bản cũ
hàng tháng. Cho nó biết quy tắc tính công là chấp nhận việc hai máy cạnh nhau tính khác nhau
cùng một ngày.

**Ngoài phạm vi, có chủ ý**: tuyển dụng, đánh giá năng lực, đào tạo. Ba thứ ấy là hệ riêng,
gắn vào HR qua `employeeId` chứ không chia bảng, và không có cái nào chặn việc trả lương.

### 9.2 Ba chỗ một hệ chấm công thuần không đỡ nổi quy mô này

Ba chỗ dưới đây là lý do phần nhân sự có mô hình dữ liệu riêng (§9.3) và luật truy vấn riêng (§9.9).

**Bảng tổng hợp không được nạp toàn bộ bản ghi vào Node.** Gọi `findMany` trên cả dải thời gian
rồi gom bằng một `Map` trong JavaScript thì ở 30 nghìn nhân viên, hai lượt mỗi ngày, một tháng là
**1,8 triệu dòng** phải qua mạng, qua bộ giải mã, rồi nằm trong heap Node cùng lúc — chỗ gãy
trước tiên và gãy dứt khoát. `reports.service.ts` vì thế gộp bằng SQL (§9.9 luật 1).

**`User` phải nối với `Employee`.** Hai bảng rời thì người lao động không đăng nhập được, chỉ có
tài khoản quản trị, và không cổng nhân viên nào dựng được. `User.employeeId` là khoá ngoại tới
hồ sơ (§9.3).

**Phòng ban là một cây, không phải một chuỗi.** Không có cây tổ chức thì câu hỏi "ai duyệt đơn
này" và "trưởng phòng thấy được những ai" không có đường trả lời. `Employee.departmentId` là
khoá ngoại vào cây `Department` (§9.3, §9.4).

### 9.3 Mô hình dữ liệu

Nhóm theo việc, không theo bảng. Mọi bảng dưới đây nằm ở `backend/prisma/schema.prisma`.

**Tổ chức**

| Bảng | Giữ gì | Ghi chú thiết kế |
|---|---|---|
| `LegalEntity` | mã, tên, mã số thuế, địa chỉ, đang dùng | đơn vị nộp BHXH và chạy lương; một nhóm công ty có nhiều pháp nhân; mỗi nhân viên và mỗi kỳ lương thuộc đúng một pháp nhân |
| `Department` | mã, tên, `parentId`, trung tâm chi phí, trưởng đơn vị, đang dùng | cây tự tham chiếu; truy vấn con cháu bằng CTE đệ quy; mã duy nhất trong một pháp nhân |
| `JobTitle` | mã, tên, bậc, nhóm lao động của D02-LT, đang dùng | tách khỏi phòng ban: một chức danh tồn tại ở nhiều phòng |
| `EmploymentContract` | loại, ngày bắt đầu, ngày kết thúc, trạng thái | **nhiều bản một người**, vì tái ký là hợp đồng mới chứ không phải sửa hợp đồng cũ |

**Danh mục là dữ liệu người dùng tự nuôi, không phải thứ đổ vào bằng seed.** Pháp nhân, phòng
ban, chức danh, loại phép, ca, ngày lễ, loại hồ sơ giấy, mẫu nhận việc, văn bản phải ký và loại
phụ cấp — mỗi thứ có đường **thêm, sửa, ngừng dùng và dùng lại** trong API và một màn hình trên
dashboard. Seed chỉ gieo đúng những gì hệ cần để khởi động; một danh mục mà chỉ seed ghi được thì
công ty thứ hai dùng hệ sẽ có ô chọn rỗng ngay ở biểu mẫu nhận người. Ba luật đi kèm:

- **Ngừng dùng, không xoá.** Dòng đã có người tham chiếu — nhân viên thuộc phòng, phiếu lương
  của pháp nhân — thì xoá là làm gãy lịch sử. Ngừng dùng giấu nó khỏi ô chọn và giữ nguyên chỗ
  cũ đã dùng nó. Danh sách quản trị có nút *Hiện cả mục đã ngừng* để dùng lại được.
- **Ngừng một mục đang gánh việc thì từ chối kèm mã.** Phòng ban còn người đang làm hoặc còn
  phòng con đang dùng trả `DEPARTMENT_IN_USE`; pháp nhân còn nhân viên, phòng ban hay kỳ lương
  đang mở trả `ENTITY_IN_USE`. Người dùng được biết phải dọn gì trước, không phải đoán vì sao
  nút không ăn.
- **Mọi lần thêm, sửa, ngừng đi vào nhật ký** (§9.24), cùng bộ từ vựng với mọi thao tác khác.

Enum cố định chỉ còn cho thứ luật hoặc máy trạng thái chốt: vai, giới tính trên tờ khai BHXH,
loại hợp đồng theo cột D02-LT, loại đơn, quan hệ người phụ thuộc theo luật thuế, và mọi trạng
thái. Danh sách nghiệp vụ mà công ty này khác công ty kia là bảng.

**Nhân sự** — `Employee` mở rộng: `departmentId`, `jobTitleId`, `managerId` (tự tham chiếu),
`hireDate`, `dateOfBirth`, `personalEmail`, `phone`, `taxCode`, `bankAccount`, `photoUrl`,
`locale`. `department` dạng chuỗi **bỏ đi**, dữ liệu cũ đổ sang `Department` theo tên.

**Mỗi người thuộc đúng một pháp nhân** — bên đứng tên hợp đồng với họ — nên
`Employee.legalEntityId` không được trống. Hồ sơ mới không nêu pháp nhân thì lấy pháp nhân của
phòng ban; không có phòng ban thì lấy pháp nhân duy nhất đang dùng; công ty có từ hai pháp nhân trở
lên mà không nêu thì trả `LEGAL_ENTITY_REQUIRED`. Kiosk, ca, loại phép, chức danh và tài khoản dùng
chung cả hệ: lượt chấm công đi theo người, và pháp nhân của một lượt là pháp nhân trên hồ sơ người ấy.

`locale` mặc định `vi` và tồn tại vì **thư hệ thống gửi đi không có chỗ nào để hỏi người nhận
muốn đọc thứ tiếng gì**. Dashboard lấy ngôn ngữ từ URL, kiosk lấy từ NVS; một job chạy lúc hai
giờ sáng thì không có cả hai. Không có cột này thì hoặc mọi người nhận tiếng Việt, hoặc người
gửi phải đoán.

**Đăng nhập** — `User` thêm `employeeId` (tuỳ chọn, duy nhất). Tài khoản quản trị thuần vẫn để
trống ô ấy; tài khoản của người lao động trỏ về hồ sơ của họ. `UserEntity` giữ các pháp nhân
một tài khoản bàn giấy phụ trách, không dòng nào là toàn hệ (§9.4). **Không gộp hai bảng**: một người
nghỉ việc thì hồ sơ phải ở lại vĩnh viễn cho bảng lương năm cũ, còn tài khoản thì tắt đúng lúc
hồ sơ đóng (§9.14).
Hai vòng đời khác nhau là hai bảng.

**Nghỉ phép** — `LeaveType`, `LeaveBalance`, `Request`, `ApprovalDelegation`. Nghỉ phép, tăng
ca, sửa công, công tác và làm từ xa dùng **chung một bảng `Request`**: chúng có cùng máy trạng
thái, cùng hộp chờ duyệt và cùng đường tới người duyệt, nên tách thành năm bảng là chép năm lần
cùng một logic. Xem §9.5.

**Lương** — `AllowanceType`, `CompensationRecord`, `CompensationAllowance`, `PayrollPeriod`,
`PayrollRun`, `Payslip`, `PayslipLine`, `Dependent`, `RetroAdjustment`, `SalaryAdvance`,
`BonusItem`, `SettlementItem`.

Những bảng sau tồn tại vì một câu hỏi mà bảng khác không trả lời được:

| Bảng | Câu hỏi nó trả lời | Vì sao không gộp |
|---|---|---|
| `AllowanceType` | "khoản ăn trưa có chịu thuế không, đóng BHXH không, miễn tới bao nhiêu, vào cột nào của D02-LT" | để mỗi dòng lương tự gõ mã và cờ thì cùng một khoản ăn trưa chịu thuế ở người này, miễn ở người kia |
| `CompensationAllowance` | "quý này công ty trả bao nhiêu tiền ăn trưa" | một ô `allowances` tổng thì câu hỏi ấy phải mở từng bản ghi ra đọc |
| `RetroAdjustment` | "khoản này thuộc kỳ nào, trả ở kỳ nào" | kỳ đã chốt không được mở lại (§9.6), nên khoản tới muộn phải có chỗ đứng riêng |
| `SalaryAdvance` | "ai đang nợ tạm ứng, khấu trừ vào phiếu nào" | việc này vẫn xảy ra; không có bảng thì nó xảy ra trong tin nhắn |
| `BonusItem` | "khoản thưởng này thuộc lượt nào, của ai, bao nhiêu" | lượt thưởng cần đầu vào riêng; nhét vào `CompensationRecord` là biến một khoản một lần thành mức lương thường xuyên |
| `SettlementItem` | "trợ cấp và đối trừ của người nghỉ này là bao nhiêu, ai ký" | `BonusItem` bị ràng `amount >= 0` nên không mang nổi một khoản trừ, và một khoản trợ cấp miễn thuế không phải là một khoản thưởng |

**Thông báo** — `Notification`, `NoticeItem`, `NotificationPreference`, `PushSubscription`. Xem
§9.21.4: một dòng `Notification` cho mỗi người nhận, một dòng `NoticeItem` cho mỗi việc mà cả nhóm
cùng nhìn.

**Chính sách** — `PayrollPolicy`, `TaxBracket`. Xem §9.7. Mọi tỷ lệ lưu bằng **điểm cơ bản
kiểu nguyên** (`800` là 8%), không lưu số thực: một phép nhân dấu phẩy động trong bảng lương là
một đồng lệch mà không ai truy ra được nguồn.

**Ngày công** — `AttendanceDay`. Xem §9.8.

**Tài liệu** — `Document`, `DocumentVersion`, `DocumentAck` cho chiều công ty phát ra;
`PersonnelFileType`, `PersonnelFile` cho chiều người nộp vào. Xem §9.16 mục 9. Hai chiều không
dùng chung bảng vì chúng trả lời hai câu hỏi ngược nhau.

**Nhận việc và nghỉ việc** — `ChecklistTemplate`, `ChecklistTemplateItem`, `ChecklistRun`,
`ChecklistTask`. Xem §9.16 mục 10. Mẫu khai theo **chức danh và phòng ban**; lúc một người vào
hoặc ra thì **sinh ra một bản thể hiện** và từ đó hai bên không còn dính nhau nữa.

Tách mẫu khỏi bản thể hiện vì sửa mẫu **không được** đổi việc đã giao cho người đang làm dở.
Hạn khai bằng **số ngày lệch so với mốc** chứ không phải ngày tuyệt đối — mốc là ngày vào làm
hoặc ngày nghỉ, và số âm là hợp lệ: "thu lại thẻ ra vào" phải xong **trước** ngày cuối.

Người phụ trách giải ra lúc sinh: `MANAGER` thành cấp trên của chính người đó, `SELF` thành họ,
`HR` **để trống ô người** và chỉ giữ vai — một việc thuộc về một quầy chứ không thuộc về một
người là sự thật, và gán bừa cho một ai đó là làm hỏng sự thật ấy.

| Bảng | Câu hỏi nó trả lời | Vì sao không gộp |
|---|---|---|
| `ChecklistTemplate` | "người mới ở vị trí này cần làm những gì" | mẫu sống lâu hơn từng lượt và sửa được mà không đụng lượt đang chạy |
| `ChecklistTask` | "việc này của ai, hạn nào, xong chưa" | một ô JSON trong `Employee` thì không lọc được "ai đang trễ" |

**Tài sản** — `Asset`, `AssetTransfer`. Xem §9.16 mục 11. `Asset` giữ **hiện trạng** (mã, loại,
mô tả, số sê-ri, ai đang giữ); `AssetTransfer` giữ **lịch sử**, một dòng cho mỗi lần cấp và mỗi
lần thu, kèm người thao tác và tình trạng lúc giao nhận.

Hai bảng chứ không một, và ô `holderId` trên `Asset` **không phải là sự thật gốc** — nó là bản
tóm tắt của dòng chuyển giao mới nhất, giữ ở đó vì câu hỏi "ai đang cầm" được hỏi nhiều lần hơn
câu hỏi "từng qua tay ai". Sửa ô ấy mà không ghi dòng là làm mất lịch sử, nên mọi đường ghi đi
qua một phép duy nhất viết cả hai trong một giao dịch.

| Bảng | Câu hỏi nó trả lời | Vì sao không gộp |
|---|---|---|
| `Asset` | "cái máy mã TS0142 giờ ai cầm, còn dùng được không" | không có ô tóm tắt thì mỗi lần hỏi phải đọc hết lịch sử |
| `AssetTransfer` | "cái máy này từng qua tay ai, hỏng từ lần giao nào" | một ô `holder` bị ghi đè không trả lời được câu nào trong hai câu đó |

### 9.4 Vai trò và phạm vi nhìn thấy

Ba vai `ADMIN`, `HR`, `VIEWER` của một hệ chấm công thuần không tả nổi bài toán này, vì **quyền ở đây không
phải chỉ là "gọi được endpoint nào", mà là "thấy được dòng nào"**. `Role` vì thế có sáu vai:

| Vai | Thấy | Sửa |
|---|---|---|
| `VIEWER` | **chỉ chính mình** — vai mặc định của một tài khoản chưa ai giao việc | không gì |
| `EMPLOYEE` | hồ sơ của **chính mình**, chấm công của mình, phép của mình, phiếu lương của mình | đơn nghỉ phép của mình, vài ô liên lạc |
| `MANAGER` | mọi thứ của `EMPLOYEE`, cộng **cây dưới quyền mình** ở những gì cần để quản việc: tên, mã, phòng ban, chức danh, liên lạc, ca, chấm công, nghỉ phép, đơn từ. **Không** thấy của cấp dưới: CCCD, mã số thuế, số BHXH, ngày sinh, tài khoản ngân hàng, lương, phiếu lương, quyết toán thuế, người phụ thuộc, tạm ứng, đơn đổi hồ sơ | duyệt hoặc từ chối đơn của cấp dưới, trừ tạm ứng lương |
| `HR` | toàn bộ hồ sơ, chấm công, nghỉ phép — hoặc chỉ của **các pháp nhân được giao** | hồ sơ, hợp đồng, phép, phân ca |
| `PAYROLL` | như `HR`, cộng **lương và phiếu lương**, cùng phạm vi pháp nhân. Riêng đơn từ (`Request`) đi theo bảng trang của §9.15, nơi vai này không có tab *Đơn từ*: nó chỉ đọc đơn của chính mình và đơn đang chờ chính nó quyết | chạy kỳ lương, chốt kỳ |
| `ADMIN` | tất cả, cộng thiết bị và người dùng | tất cả |

**Quản lý thấy người, không thấy giấy tờ và tiền của người.** Duyệt phép và xếp ca không cần số
CCCD hay số tài khoản của cấp dưới; một trưởng nhóm đọc được lương cả cây là một cái bảng lương
bị chép ra ngoài bàn nhân sự. Hai cách thu hẹp, theo loại dữ liệu:
- **Lương và giấy tờ riêng** — phiếu lương, quyết toán thuế, mức lương, người phụ thuộc, đơn
  đổi hồ sơ, lịch sử đồng ý dữ liệu khuôn mặt — dùng phạm vi `deskOrSelfEmployeeIds`: bàn nhân
  sự thấy tất, còn lại chỉ thấy mình, đúng như tạm ứng lương.
- **Hồ sơ nhân viên** vẫn mở theo cây, nhưng khi người xem là quản lý và dòng không phải của
  chính họ thì các cột `dateOfBirth`, `nationalId`, `taxCode`, `socialInsuranceNo`,
  `bankAccount`, `bankName` trả về rỗng. Xuất Excel chỉ dành cho `ADMIN`, `HR`, `PAYROLL`.

**Bàn giấy có thể chỉ phụ trách vài pháp nhân.** Nhóm công ty có người làm lương riêng cho từng
công ty con thì người làm lương của công ty A không được đọc lương, giấy tờ hay đơn từ của công ty
B. Nên tài khoản `HR` và `PAYROLL` mang một **danh sách pháp nhân phụ trách** (`UserEntity`), do
`ADMIN` đặt trên màn `Tài khoản` cùng chỗ giao vai; danh sách trống là **toàn hệ**, đúng như mọi
tài khoản bàn giấy có từ trước. `ADMIN` luôn toàn hệ. Quản lý, nhân viên và `VIEWER` không mang
danh sách: họ vốn thu hẹp theo cây hay theo chính mình, và cây báo cáo vắt qua hai pháp nhân vẫn
duyệt bình thường. Danh sách **không suy ra từ hồ sơ được gắn**: người làm lương ở công ty mẹ vẫn
làm được cho công ty con. Pháp nhân còn tài khoản phụ trách thì không xoá được.

- **Quyền đi theo vai, người đi theo pháp nhân.** Bàn giấy bị giới hạn vẫn là bàn giấy — xem đủ
  giấy tờ, đọc phiếu nháp, duyệt hàng chờ của vai mình — chỉ là trên người thuộc các pháp nhân nó
  phụ trách. Nên phạm vi trả hai thứ tách nhau: vai ấy có quyền bàn giấy không, và tập pháp nhân
  nó chạm tới (`null` là toàn hệ). Gộp làm một danh sách người thì `HR` bị giới hạn mất quyền đọc
  giấy tờ, còn `PAYROLL` bị giới hạn bỗng duyệt được đơn nghỉ. Dòng của **chính** tài khoản (đơn,
  công, phiếu lương, việc của mình) luôn trong tầm, kể cả khi hồ sơ của nó thuộc pháp nhân khác;
  danh bạ, báo cáo và file xuất theo pháp nhân thì không tính nó vào.
- **Ngoài phạm vi là không có.** Hồ sơ, đơn, phiếu, kỳ lương hay báo cáo của pháp nhân khác trả
  đúng mã không-tìm-thấy của loại ấy, như quản lý hỏi người ngoài cây; danh sách và số đếm chỉ đếm
  trong phạm vi. Ghi cũng vậy, kể cả **đích** của một lần chuyển: sửa hồ sơ, chuyển phòng ban,
  nhập Excel hay thao tác hàng loạt không đưa được ai sang pháp nhân mà tài khoản không phụ trách.
- **Phiếu lương thuộc hai pháp nhân.** Phiếu là của pháp nhân phát nó (pháp nhân của kỳ) và của
  pháp nhân người ấy đang thuộc. Người chuyển pháp nhân thì bàn giấy cũ vẫn thấy đủ phiếu của kỳ
  mình phát — danh sách khớp tổng và file ngân hàng — còn bàn giấy mới thấy cả phiếu cũ, vì nó
  quyết toán thuế cả năm và trả lời khiếu nại của người ấy.
- **Danh mục chung chỉ đọc.** Loại phép, ca, chức danh, loại phụ cấp, mẫu nhận việc, loại hồ sơ
  giấy, văn bản phải ký, cùng ngày lễ và chính sách lương để trống pháp nhân là của cả nhóm công
  ty; sửa chúng là sửa cho mọi pháp nhân. Tài khoản bị giới hạn đọc được, ghi thì nhận
  `403 GROUP_WIDE_ONLY`. Ngày lễ và chính sách gắn đúng pháp nhân nó phụ trách thì nó ghi được.
- **Tài sản theo người giữ.** `Asset` không gắn pháp nhân. Tài khoản bị giới hạn thấy tài sản
  người trong phạm vi đang giữ và tài sản còn trong kho, để còn cấp phát.
- **Đổi phạm vi là đổi vé.** Vé access mang danh sách (`ent`), nên đổi danh sách đóng mọi phiên
  của tài khoản ấy như đổi vai (§9.23), cắt luôn ổ cắm realtime, và xếp lại người nhận của mọi
  việc chung đang mở về những người vừa vào hay vừa ra khỏi phạm vi (§9.21.4). Một lần đổi từ toàn
  hệ xuống một pháp nhân chạm cả nghìn việc, nên việc xếp lại là job `notice-rescope` trên hàng
  `notify`, không chạy trong request; job hỏng hẳn thì lượt đối soát mỗi giờ xếp lại thay.

Phạm vi ấy đi tới **mọi** đường đọc của bàn giấy, không riêng REST: hộp chờ duyệt và chuông —
hàng chờ của bàn giấy, nhắc hạn hợp đồng và thử việc, việc nhận việc chỉ tới tài khoản phụ trách
pháp nhân của người ấy hoặc tài khoản toàn hệ, tóm tắt chấm công đầu ngày chỉ đếm trong phạm vi —;
tin realtime có chủ; tìm kiếm toàn cục; báo cáo và bảng công; file xuất (danh bạ, phiếu lương, ngân
hàng, sổ lương, D02-LT, biến động BHXH, tài sản); nhập Excel và thao tác hàng loạt. Trên dashboard,
ô chọn pháp nhân chỉ liệt kê pháp nhân trong phạm vi.

**Luật ấy có công cụ giữ, vì nó chạm hơn trăm route.** Mỗi route mà `HR` hay `PAYROLL` gọi được
khai mình thuộc loại nào bằng `@Reach(...)`: `person` (dòng của từng người, thu hẹp trong service),
`entity` (dòng của một pháp nhân, thu hẹp trong service), `catalogue` (danh mục chung — guard trả
`GROUP_WIDE_ONLY` cho lượt ghi của tài khoản bị giới hạn). `tools/check_routes.py` fail khi một
route như thế chưa khai. Mỗi loại có e2e "tài khoản của A không đọc được B".

**Không ai duyệt việc của chính mình.** Luật 2 của §9.17 mục 6 áp cho **mọi** thứ duyệt được,
không riêng đơn đổi hồ sơ: đơn phép và đơn sửa công, sửa ngày công, khiếu nại lương, người phụ
thuộc, tạm ứng, giấy xác nhận, việc trong checklist mà một vai khác phụ trách, mức lương, khoản
thưởng và khoản chốt cuối, hợp đồng — tạo mới hay chuyển trạng thái —, và lịch nghỉ việc — đổi
ngày hay huỷ. Người duyệt là người xin, hay là người mà việc ấy nói về, thì trả `SELF_DECISION`,
kể cả khi người ấy là `ADMIN`. Hộp chờ duyệt vốn đã giấu đơn của chính mình; luật này chặn cả
đường gọi thẳng API.

**Luật ấy chỉ đứng được khi biết ai đứng sau tài khoản.** Phép so mã nhân viên của việc với mã
nhân viên của người bấm không thấy gì khi tài khoản không gắn hồ sơ: rỗng thì khác mọi mã, nên
một tài khoản bàn nhân sự không gắn hồ sơ **lọt qua mọi luật tự duyệt** — tự đặt lương mình, tự
chốt khoản nghỉ việc của mình — mà không cần gian lận gì. Vì vậy `HR` và `PAYROLL` phải gắn đúng
hồ sơ của người cầm tài khoản (đoạn giao vai dưới đây). Một tài khoản bàn nhân sự có từ trước mà
chưa gắn thì vẫn đăng nhập và vẫn đọc được, nhưng mọi đường quyết định có luật tự duyệt từ chối
nó bằng `DESK_NEEDS_EMPLOYEE` cho tới khi một `ADMIN` gắn hồ sơ. Khi việc tự nó cho biết người
bấm chính là người xin — đơn đổi hồ sơ do chính tài khoản ấy gửi — thì câu trả lời vẫn là
`SELF_DECISION`. `ADMIN` được để trống: người quản trị hệ thống không nhất thiết là nhân viên, và
một `ADMIN` có hồ sơ thì luật tự duyệt vẫn chặn như mọi vai.

**Luật này có một công cụ giữ, vì nó là loại luật sẽ mục.** `tools/check_routes.py` đọc mọi
controller và fail khi một route **vừa không mang `@Roles` vừa không nhận `@CurrentViewer`** —
một route như thế không biết ai đang hỏi và cũng không ai bảo nó chặn ai, nên nó trả cả bảng
cho bất kỳ tài khoản nào đăng nhập được. Hai cách đi qua, và chỉ hai: gắn vai, hoặc nhận người
gọi rồi thu hẹp theo dòng.

Route cố ý mở cho mọi người — `POST /auth/login`, `GET /leave-types` mà biểu mẫu gửi đơn cần —
khai tên trong chính file công cụ kèm lý do. Danh sách miễn trừ nằm trong diff có người đọc,
không nằm trong trí nhớ ai đó.

**Thu hẹp theo dòng thì phải thu hẹp cả khoá đệm.** Một báo cáo đệm theo khoảng thời gian rồi
mới thêm phạm vi là một báo cáo mà quản lý đọc trước sẽ **cho quản trị đọc lại bản hẹp**, và
ngược lại. Khoá đệm phải mang phạm vi của người hỏi, nếu không thì lớp đệm biến một phép thu
hẹp đúng thành một lỗ rò hai chiều.

**Feed realtime là một đường đọc, và nó chịu đúng hai luật trên.** Một ổ cắm không hỏi ai đang
nghe là đường rộng nhất trong cả hệ: nó không có `@Roles` để `check_routes.py` soi, không có
mệnh đề `where` để thu hẹp, và một lần `emit` cho cả namespace là **phát mọi lượt chấm công của
mọi người cho bất kỳ ai nối được tới cổng**. Nên:

- **Mở ổ cắm phải xuất trình cùng thứ vé mà REST đòi.** Token đi trong `auth` lúc bắt tay; sai
  hoặc thiếu thì đóng ngay, không phải đóng sau khung đầu tiên.
- **Mỗi ổ cắm nhớ tài khoản mở nó và phạm vi của tài khoản ấy.** Phạm vi lấy từ đúng
  `visibleEmployeeIds` mà mọi service của §9 đang dùng — không có phép tính phạm vi thứ hai để
  lệch với phép thứ nhất.
- **Tin đi theo người nghe, không theo namespace.** Năm loại tin, ba kiểu người nhận:

| Tin | Mang gì | Tới ai |
|---|---|---|
| `device`, `event` | tin của kiosk | chỉ `ADMIN` — §9.15 xếp `Kiosk` vào riêng vai đó |
| `attendance` | một lượt chấm công | người thấy được **chính dòng ấy**: `ADMIN` và bàn giấy toàn hệ thấy tất, bàn giấy bị giới hạn thấy người của pháp nhân nó phụ trách, quản lý thấy cây dưới quyền mình, còn lại thấy mình |
| `change` | tên tài nguyên vừa bị ghi, không id, không giá trị | như `attendance`, tính theo nhân viên sở hữu dòng vừa ghi |
| `notice` | chỉ tham chiếu, bốn dạng: `new` (id dòng, `kind`, nhóm), `item` (khoá việc, trạng thái, kết quả, người làm, lúc), `read` (id hoặc tất cả), `punch` (giờ, kiosk, có trễ không) — không tên, không câu, không tiền (§9.21.4) | `new`, `read`: đúng một tài khoản đăng nhập, trên mọi máy của nó; `item`: mọi tài khoản đang giữ một dòng của việc ấy; `punch`: mọi máy của chính người chấm |

Phạm vi chốt lúc bắt tay chứ không tra lại mỗi khung — một lượt quẹt không đáng một CTE đệ quy.
Cái giá là một lần chuyển bộ phận chỉ ăn vào lần nối lại sau; §9.23 vốn đã đóng mọi phiên ở
những lần đổi đáng kể, nên cửa sổ lệch đúng bằng tuổi một ổ cắm đang mở.

**Ghi xong là báo, để không màn nào phải tải lại.** Quản lý duyệt một đơn thì người gửi đang mở
trang phải thấy kết quả ngay, và một bàn nhân sự thứ hai đang mở cùng danh sách cũng vậy. Nên
**mọi lần ghi REST thành công** của một người đăng nhập phát một tin `change`, do một interceptor
toàn cục đứng cạnh `AuditInterceptor` phát chứ không do từng service tự nhớ: đường ghi mới thêm
có tin mà không ai phải thêm dòng nào.

- **Tin nói *cái gì* đổi, không nói đổi *thành gì*.** Thân tin là các đoạn tĩnh của mẫu route —
  `/employees/:id/contracts` cho ra `employees`, `contracts`. Trình duyệt nhận thì **tự hỏi lại
  qua REST**, nên mọi luật thu hẹp ở trên vẫn đứng nguyên: tin không chở được thứ gì mà REST
  không cho chính người ấy đọc.
- **Chủ dòng quyết định ai nghe.** Chủ là tham số `:employeeId`, hoặc `:id` ngay sau
  `employees`, hoặc `employeeId` trên dòng trả về; lô trả về nhiều dòng — một mảng, hoặc mảng
  `rows` đứng cạnh các con số về chúng — thì mỗi dòng một chủ; route `me/…` thuộc chính người gọi. Có chủ thì bàn giấy bị giới hạn chỉ nghe khi chủ thuộc pháp nhân nó phụ trách. Không tìm ra chủ thì chỉ ba vai bàn giấy nghe, kể cả tài khoản bị giới hạn vì tin không chở gì —
  trừ **bảng mọi người cùng đọc** (ngày lễ, loại phép, phòng ban, chức danh, pháp nhân, cây tổ
  chức, tài liệu, ca), những bảng ấy tới mọi người. `auth` không phát gì; `notifications`
  chỉ tới các máy khác của chính tài khoản ấy.
- **Tin đi sau khi handler trả về**, tức sau khi giao dịch đã commit. Phát sớm hơn thì trình
  duyệt hỏi lại và nhận đúng bản cũ — cùng cái bẫy lượt quẹt đã gặp ở `attendance`.
- **Đoạn đầu khoá query trùng đoạn đầu đường REST nó đọc** — `["requests", …]` đọc `/requests`.
  Nhờ quy ước ấy `ws.ts` chỉ xoá đúng khoá trùng tên, cộng một bảng nhỏ cho hệ quả lan sang chỗ
  khác: duyệt đơn nghỉ đổi số dư phép và bảng công, chạy lương đổi phiếu lương, sửa ca đổi lịch
  ca của tôi.
- **Gom rồi mới hỏi lại.** Một lô ghi hàng trăm dòng là hàng trăm tin; trình duyệt gom khoá
  trong 300 ms rồi xoá một lần, cho cả năm loại tin.
- **Nối lại thì hỏi lại hết.** Tin phát lúc ổ cắm đứt là tin mất, và điện thoại khoá màn là
  đứt; lần nối lại xoá mọi khoá đang mở chứ không tin rằng không có gì xảy ra.
- **Vé hết hạn thì trình duyệt tự đổi vé rồi nối lại.** Server cắt ổ cắm mang vé quá hạn ở
  lần phát kế tiếp, mà socket.io không tự nối lại sau một lần server cắt — thiếu bước này thì
  một tab mở quá tuổi vé access (15 phút) im lặng mãi. Bị cắt hai lần trong 30 s nghĩa là
  server từ chối chứ không phải vé hết hạn, nên trang báo mất kết nối thay vì đổi vé liên tục.
- **Hỏi định kỳ ở lại làm lưới đỡ.** Chuông 60 s và hộp chờ duyệt vẫn tự hỏi, vì có mạng chặn
  WebSocket, và ổ cắm không nối được thì trang vẫn phải tới được số đúng.

**`VIEWER` là vai mặc định, nên nó phải là vai *hẹp nhất*, không phải vai rộng nhất.** `User.role`
mặc định `VIEWER`; nếu vai ấy nằm trong nhóm không thu hẹp phạm vi thì **mọi tài khoản mới sinh
ra đã đọc được cả công ty** — và đường đọc nào không gắn `@Roles` thì không có gì chặn nó. Một
vai mặc định rộng là thứ sai theo hướng tệ nhất: sai âm thầm, và sai với **tài khoản chưa ai
kịp nghĩ tới**. `VIEWER` vì vậy thu hẹp về đúng hồ sơ của chính nó, y như `EMPLOYEE`; muốn có
người chỉ đọc mà đọc được cả công ty thì đó là một vai phải **giao có chủ đích**, không phải
thứ rơi ra từ giá trị mặc định.

**Tách `PAYROLL` khỏi `HR` là quyết định có chủ ý.** Người sửa hồ sơ và người chốt bảng lương
không nên là cùng một tài khoản: ai đổi được lương cơ bản rồi tự chạy kỳ lương thì không còn
ai đối chiếu. Tách ra là bước rẻ nhất để có được điều đó.

**Vai được giao trên màn `Tài khoản`, trừ `MANAGER` — vai ấy tự tính.** `ADMIN` giao được cả sáu
vai. `EMPLOYEE` và `MANAGER` phải gắn một hồ sơ nhân viên, vì cả hai đọc theo một người cụ thể
trong công ty (`ROLE_NEEDS_EMPLOYEE`). `HR` và `PAYROLL` phải gắn hồ sơ của chính người cầm tài
khoản, vì luật tự duyệt ở trên chỉ thấy được người có hồ sơ (`DESK_NEEDS_EMPLOYEE`). `ADMIN` và
`VIEWER` gắn hoặc không. Luật kiểm ở mọi lần mở tài khoản và mọi lần đổi vai; khoá, mở khoá hay
đổi email một tài khoản cũ chưa gắn thì không bị chặn, để quản trị viên luôn khoá được nó. Tách
`PAYROLL` mà không có đường giao `PAYROLL` thì cái tách ấy chỉ nằm trên giấy: chỉ còn `ADMIN` chạy
được kỳ lương.

**Một tài khoản đi với đúng một người từ lúc mở, và đăng nhập bằng email liên lạc của người ấy.**
Mở tài khoản cho một người — từ hồ sơ, hàng loạt, hay trên màn `Tài khoản` khi chọn người — lấy
**email liên lạc trong hồ sơ** làm email đăng nhập; không ai gõ tay địa chỉ ấy, và hồ sơ chưa có
email liên lạc thì chưa mở được (`NO_EMAIL`). Sau khi mở, hai thứ không sửa tay được:

- **Hồ sơ gắn kèm.** `PATCH /users/:id` không nhận `employeeId`. Đổi hồ sơ gắn là trao cho người
  đang cầm email và mật khẩu của tài khoản quyền đọc công, phiếu lương, tài liệu và gửi đơn dưới
  tên người mới, và trộn lịch sử của hai người vào một tài khoản. Gắn nhầm thì khoá tài khoản ấy
  rồi mở tài khoản mới từ đúng hồ sơ.
- **Email đăng nhập của tài khoản gắn hồ sơ.** Nó đi theo email liên lạc: đơn đổi email liên lạc
  (§9.17 mục 6 luật 3) được duyệt thì email đăng nhập đổi theo trong cùng giao dịch, và đơn xin một
  địa chỉ đang là email đăng nhập của tài khoản khác bị từ chối ngay lúc xin (`EMAIL_TAKEN`). Sửa
  thẳng trả `EMAIL_FOLLOWS_PROFILE`: một ô email ở màn quản trị là cửa sau của chính đơn ấy
  (§9.17 mục 6 luật 1).

Tài khoản không gắn hồ sơ — `ADMIN` hay `VIEWER` không thuộc nhân sự công ty — giữ địa chỉ quản trị
viên gõ lúc mở, và chỉ quản trị viên đổi được. Đánh đổi: nhân sự không sửa thẳng một email đăng nhập
gõ sai mà phải xin hộ một đơn đổi email liên lạc, và một người khác duyệt (luật 2) — chậm hơn một
bước, đổi lại mỗi lần đổi địa chỉ nhận thư đăng nhập đều có con mắt thứ hai và một thư báo về địa
chỉ cũ. Tài khoản mở trước luật này có thể đang đăng nhập bằng một địa chỉ khác email liên lạc; nó
giữ nguyên tới lần duyệt đơn kế tiếp, không đồng bộ ngược, vì đổi lặng lẽ tên đăng nhập của người
đang dùng là khoá họ ra ngoài.

`MANAGER` thì **không ai phải nhớ mà giao**: một tài khoản `EMPLOYEE` có cấp dưới trực tiếp đang
làm là `MANAGER`, hết cấp dưới thì về `EMPLOYEE`. Hệ tính lại mỗi khi `managerId` của ai đó đổi —
sửa hồ sơ, nhập Excel, tái cơ cấu, nghỉ việc — cho cả quản lý cũ lẫn quản lý mới, trong cùng giao
dịch, và **chỉ đổi qua lại giữa hai vai ấy**: tài khoản đang là `HR`, `PAYROLL`, `ADMIN` hay
`VIEWER` không bị động tới. Tính một lần lúc mở tài khoản là để người lên làm quản lý sau đó mãi
là `EMPLOYEE`: không thấy cấp dưới, không thấy hộp chờ duyệt, trong khi đơn của cấp dưới vẫn
được gửi tới họ và nằm yên ở đó. Cùng lý do, đổi quản lý thì **đơn đang chờ đi theo**: người
duyệt của mọi đơn `PENDING` chuyển sang quản lý mới trong cùng giao dịch, như tái cơ cấu vẫn làm.

**Khoá tài khoản là một trạng thái, không phải xoá.** `User.active = false` chặn đăng nhập,
đóng mọi phiên ngay (§9.23) và cắt cả ổ cắm realtime đang mở — ổ cắm kiểm cùng mốc đóng phiên
mà REST kiểm. Mở khoá trả lại đúng vai cũ; tài khoản của người đã nghỉ việc không mở khoá qua
đường này. Hai chốt giữ cho quản trị không tự khoá mình ra ngoài: **không ai hạ vai hay khoá
chính mình**, và không thao tác nào được để hệ còn không một `ADMIN` đang dùng — kể cả đóng hồ
sơ nhân viên mà một tài khoản `ADMIN` gắn vào (§9.14). Đếm quản trị là đếm tài khoản `active`,
không đếm tài khoản đã khoá, và đếm ngay trong giao dịch của lần ghi, khoá các dòng `ADMIN` đang
dùng (`FOR UPDATE`) để hai lượt song song không cùng thấy còn người kia. Danh sách tài khoản
hiện trạng thái của từng cái — đang dùng, chờ đặt mật khẩu, đã khoá — cùng người và phòng ban nó
gắn với, tìm được theo email, mã và tên, lọc được theo vai, phòng ban và trạng thái.

**Phạm vi dòng thi hành ở tầng service, không ở tầng controller.** Guard chỉ trả lời "vai này
được gọi đường này không"; câu hỏi "được thấy dòng nào" phải đi vào chính mệnh đề `where`. Đặt
nó ở controller là sớm muộn có một endpoint quên lọc và trả cả bảng lương công ty cho một người.
Nên mọi service của §9 nhận một **`Viewer`** (id người gọi, vai, id nhân viên, tập phòng ban
dưới quyền, tập pháp nhân phụ trách) và tự thu hẹp truy vấn.

Cây dưới quyền tính bằng **CTE đệ quy trên `managerId`**, có nhớ đệm, vì một trưởng bộ phận ở
công ty mười nghìn người có thể có vài nghìn cấp dưới và hỏi lại mỗi request là tự phạt.

**Mở đăng nhập hàng loạt không sinh mật khẩu nào.** Sinh mật khẩu thì hỏng theo hai cách
đo được. Mỗi tài khoản tốn một lần băm scrypt — **302 tài khoản mất 8.604 ms**, tức ba mươi
nghìn người là **860 giây trong một request**, không proxy nào chờ nổi. Và mật khẩu sinh ra chỉ
tồn tại **trong chính câu trả lời**, nên một lượt đứt giữa chừng để lại hàng trăm tài khoản mà
không ai đăng nhập được, cứu bằng cách quản trị viên đặt lại từng cái một. Một lệnh mà **hỏng
nửa chừng là mất dữ liệu** thì không phải lệnh chạy lại được.

Nay lệnh tạo **tài khoản chưa dùng được**, kèm mỗi người một **liên kết đặt mật khẩu dùng một
lần** gửi qua thư. Bốn điều đi theo, mỗi điều bịt một chỗ:

- **Cột băm mật khẩu giữ một giá trị không khớp được với gì.** Nó không rỗng, nên đường đăng
  nhập **không mọc thêm một nhánh `null`** — thứ mà quên kiểm một chỗ là mở toang. Phép so
  khớp vốn đã từ chối mọi lược đồ nó không biết, nên một tài khoản chưa đặt mật khẩu **hỏng
  đóng** mà không cần biết gì về khái niệm ấy.
- **Máy chủ giữ băm của liên kết, không giữ liên kết.** Bản rõ rời hệ thống đúng một lần, trong
  thư. Rò cơ sở dữ liệu không cho ai đặt lại mật khẩu của người khác.
- **Gửi thư vào hàng đợi, và giao hai lần là vô hại**: cùng một liên kết tới hai lần thì lần
  dùng đầu đóng nó lại. Đây mới là hình dạng §9.9 luật 5 muốn, và bản có mật khẩu không thể có
  vì job nền không có chỗ trả bản rõ về cho người.
- **Không còn gì để mất khi đứt.** Lượt chạy lại mở tiếp cho những người vẫn chưa có tài khoản;
  thư mất thì phát lại liên kết. `PROVISION_BATCH` vẫn còn nhưng đổi nghĩa: nó giới hạn **cỡ
  câu lệnh**, không còn giới hạn thời gian, vì không còn phép băm nào trong đường đi.

Liên kết **dùng một lần**, và mỗi tài khoản chỉ có **một liên kết sống**: phát liên kết mới, dùng
một liên kết, hay đổi mật khẩu đều đóng mọi liên kết còn lại của tài khoản ấy. Không có luật này
thì một liên kết cũ nằm trong hộp thư bị lộ vẫn đổi được mật khẩu sau khi chủ đã tự đổi. Hạn của
liên kết theo cửa phát nó: lượt mở tài khoản và quản trị viên phát lại sống
`PASSWORD_SETUP_TTL_HOURS` (72), vì người nhận có thể chưa đọc thư ngay; liên kết tự xin từ màn
đăng nhập sống `PASSWORD_RESET_TTL_MINUTES` (60), vì người xin đang đứng trước màn hình, và một
liên kết khôi phục nằm lâu trong hộp thư là một cửa sau. Hết hạn, đã dùng, hay quên mất mật khẩu
— cả ba đi qua **đúng liên kết ấy**, và có ba cửa mở nó: lượt mở tài khoản đầu tiên, quản trị
viên phát lại, và chính người ấy tự xin từ màn đăng nhập. Một luồng khôi phục thứ hai là một chỗ
nữa để quên vá.

**Mật khẩu đổi thì chủ nhận thư báo, và thư cho chủ một nút "Không phải tôi".** Đặt qua liên kết
hay đổi tại chỗ đều gửi một thư "mật khẩu vừa đổi" tới địa chỉ của tài khoản: người bị chiếm tài
khoản biết ngay, thay vì phát hiện khi không đăng nhập được nữa. Thư mang đúng một liên kết, tới
trang `not-me`: dùng một lần, sống `PASSWORD_ALARM_TTL_HOURS` (72), máy chủ giữ băm của nó ở bảng
`PasswordAlarm` chứ không giữ bản rõ, như liên kết đặt mật khẩu. Mở liên kết **chưa làm gì**: trang
hỏi lại bằng một nút, vì bộ lọc thư của nhiều hộp mở sẵn mọi liên kết để soi. Bấm nút thì trong một
lượt máy chủ đóng mọi phiên, đóng mọi liên kết đặt mật khẩu còn sống, thay băm mật khẩu bằng đúng giá trị không khớp được với gì của tài khoản chưa đặt mật khẩu, rồi gửi ngay một liên kết đặt
lại sống `PASSWORD_RESET_TTL_MINUTES` — tức là đúng luồng xin lại, theo đúng luật một liên kết sống,
không phải một luồng khôi phục thứ hai. Từ cú bấm tới lúc chủ đặt mật khẩu mới qua liên kết ấy, không mật khẩu nào mở được tài khoản: kẻ vừa đổi mật khẩu không đăng nhập lại được trong lúc liên kết còn sống, nên cũng không có phiên nào để đổi mật khẩu tại chỗ — lần đổi ấy sẽ đóng đúng liên kết vừa gửi cho chủ. Bấm lần hai, hay bấm khi đã hết hạn, nhận `ALARM_SPENT`. Kẻ
chiếm tài khoản đổi mật khẩu thì chủ lấy lại bằng một cú bấm, mà kẻ ấy không chặn được thư vì địa
chỉ nhận không đổi được từ trong tài khoản: tài khoản gắn hồ sơ chỉ đổi nó qua một đơn có người thứ
hai duyệt và có thư báo về địa chỉ cũ, tài khoản không gắn hồ sơ thì chỉ quản trị viên đổi.

**Màn xin lại trả lời giống hệt nhau dù địa chỉ ấy có tài khoản hay không, cả về nội dung lẫn thời gian.** Một câu trả lời
khác đi biến nó thành chỗ dò danh sách nhân sự của công ty: gõ vào một tệp email và đọc xem cái
nào được nhận — hay bấm giờ xem cái nào trả lời chậm hơn. Nên cửa không tra tài khoản: nó đếm nhịp rồi xếp đúng một job `password-forgot` vào hàng `notify`, có tài khoản hay không cũng vậy, và worker mới tra địa chỉ, rồi phát liên kết hoặc không làm gì. Nó có hai nhịp tính theo **giờ** chứ không theo phút như cửa đăng nhập, vì mỗi
lượt ở đây gửi đi một lá thư chứ không chỉ tốn một phép so: `FORGOT_ATTEMPTS_PER_HOUR` theo IP,
và `FORGOT_PER_EMAIL_PER_HOUR` (3) theo **địa chỉ nhận**, đếm cả địa chỉ không có tài khoản.
Nhịp thứ hai là thứ chặn kẻ xoay IP để dội thư vào một hộp và đốt hết hạn ngạch SMTP mà phiếu
lương cũng dùng. Quá nhịp thì câu trả lời vẫn y như cũ, chỉ không có thư nào đi.

**Đổi mật khẩu thì phải nhập mật khẩu đang dùng.** Một phiên bị chiếm vốn đã đọc được mọi thứ;
cho nó đổi luôn mật khẩu là cho nó **khoá chủ tài khoản ra ngoài**, và người mất tài khoản hết
đường tự lấy lại. Hỏi lại mật khẩu cũ không cứu được dữ liệu đã lộ — nó giữ cho cửa quay lại
vẫn mở. Tài khoản chưa từng đặt mật khẩu không đi cửa này được: băm của nó không khớp với gì,
nên đường duy nhất của nó vẫn là liên kết. Tài khoản đã có ứng dụng xác thực thì đưa thêm **một mã**
của bước mã: thiếu mã là `400 MFA_CODE_NEEDED`, mã sai đi qua đúng phép kiểm và đúng bộ đếm sai của
lượt đăng nhập (luật 4 và 6 bên dưới), nên sai đủ lần thì bước mã khoá như ở cửa đăng nhập. Kẻ cầm
một phiên và đoán trúng mật khẩu vẫn không đổi được mật khẩu khi thiếu điện thoại của chủ.

**Mật khẩu mới phải mới, không phổ biến và không chứa chính người ấy**, ở cả hai cửa — đặt qua
liên kết và đổi tại chỗ. Ngoài độ dài 12–200 ký tự, máy chủ từ chối bằng mã riêng:

- `PASSWORD_UNCHANGED` — trùng mật khẩu đang dùng: đổi mà không đổi gì là để lại đúng cái đã lộ.
- `PASSWORD_COMMON` — nằm trong danh sách mật khẩu phổ biến, so không phân biệt hoa thường. Danh
  sách nằm sẵn trong repo (`common-passwords.generated.ts`), sinh bằng `make password-list` từ tệp
  một triệu mật khẩu của SecLists (giấy phép MIT, sha256 ghim trong Makefile), giữ những mục từ 12
  ký tự trở lên vì ngắn hơn đã bị độ dài chặn. Máy chủ **không gọi dịch vụ ngoài** để tra mật khẩu:
  gửi mật khẩu, dù đã băm một phần, ra khỏi hệ là đúng thứ §7.2 cấm.
- `PASSWORD_PERSONAL` — chứa phần trước `@` của email, họ tên viết liền bỏ dấu, hay mã nhân viên
  của chính tài khoản ấy: những thứ kẻ đoán biết trước tiên.

Form đổi có hai ô mật khẩu mới, nút chỉ bật khi hai ô khớp nhau, và một thanh độ mạnh chỉ để gợi ý;
luật thật nằm ở máy chủ.

Cả hai đường đều **đóng mọi phiên**, như §9.23 đòi ở cùng một câu với nghỉ việc và tắt tài khoản.

**Ba vai giữ tiền và quyền thì đăng nhập bằng hai yếu tố.** Mật khẩu của một `ADMIN`, `HR` hay
`PAYROLL` lộ ra là lộ bảng lương, số CCCD và quyền giao vai của cả công ty, mà mật khẩu lộ qua
những đường hệ này không chặn được: dùng lại ở trang khác, gõ vào trang giả, máy nhiễm mã độc. Nên
các vai khai ở `MFA_ROLES` (mặc định đúng ba vai ấy) phải đưa thêm một mã sáu số từ ứng dụng xác
thực — TOTP theo RFC 6238: HMAC-SHA1, 6 số, bước 30 giây, loại mà Google Authenticator, Microsoft
Authenticator hay 1Password đều đọc. Vai khác không bị hỏi: nhân viên chấm công trên điện thoại
không giữ gì của người khác, và một bước thêm ở đó là một lý do để bỏ ứng dụng. Chính sách đi theo
vai **hiện tại** của tài khoản; đổi vai vốn đã đóng mọi phiên (§9.23), nên lần đăng nhập sau áp
đúng luật mới. `MFA_ROLES=none` tắt hẳn bước mã, và đó là mặc định khi `NODE_ENV=test`: các bộ
e2e đăng nhập bằng tài khoản mồi hàng trăm lần mỗi phút, còn bộ của bước mã tự bật nó. Tám luật:

1. **Thiếu mã thì không có vé.** Mật khẩu đúng của một tài khoản thuộc `MFA_ROLES` chỉ đổi được
   một **vé chờ** sống `MFA_CHALLENGE_MINUTES` (10, đủ cho lần ghi danh đầu, khi người dùng còn
   phải cài ứng dụng xác thực): không access token, không cookie refresh, không dòng `Session`.
   Vé chờ là JWT ký bằng một khoá dẫn từ `MFA_KEY` (HKDF, mỗi mục đích một khoá con), nên không
   chỗ kiểm vé access nào nhận nó. Qua bước mã thì vé access mang cờ `mfa`
   và dòng `Session` ghi `mfaAt`. `JwtStrategy` và ổ cắm realtime từ chối vé của một vai thuộc
   `MFA_ROLES` mà thiếu cờ ấy, lượt gia hạn từ chối phiên chưa qua bước mã, cả hai bằng
   `401 MFA_REQUIRED`. Phiên mở trước ngày bật, hay mở khi vai chưa bị hỏi, vì thế không sống qua
   lần gia hạn kế tiếp. Trình duyệt cất vé chờ của bước mã trong `sessionStorage` của tab tới khi
   nó hết hạn, để điện thoại bỏ tab lúc chủ mở ứng dụng xác thực vẫn quay về đúng bước mã. Vé của
   bước ghi danh thì không cất: khoá bí mật nó đưa ra không được rời trang đang vẽ nó (luật 2).
2. **Lần đầu ghi danh ngay trong lượt đăng nhập.** Tài khoản chưa có ứng dụng xác thực thì vé
   chờ dẫn sang bước ghi danh: máy chủ sinh khoá bí mật 160 bit, trình duyệt tự vẽ mã QR
   `otpauth://` từ nó (không gửi khoá cho dịch vụ nào), người dùng quét rồi gõ mã đầu tiên. Mã
   đúng thì khoá thành khoá thật, mười mã dự phòng hiện ra **đúng một lần**, rồi phiên mới mở.
   Không có đường nào để một vai bàn giấy dùng hệ thống khi chưa ghi danh. Cái giá là kẻ cầm mật
   khẩu của một tài khoản **chưa ghi danh** ghi danh được điện thoại của chính hắn, nên lần ghi
   danh nào cũng gửi thư cho chủ tài khoản, như đổi mật khẩu.
3. **Khoá bí mật mã hoá lúc lưu.** AES-256-GCM dưới khoá con của `MFA_KEY`, kèm `userId` làm dữ
   liệu xác thực đi kèm, nên chép khoá của người này sang dòng của người khác thì giải mã hỏng
   chứ không mở được gì. Rò cơ sở dữ liệu một mình không sinh ra mã nào. `MFA_KEY` chỉ nằm ở
   `.env` của VPS. Mất nó thì không mất dữ liệu nghiệp vụ nào: mọi người được đặt lại rồi ghi
   danh lại.
4. **Một mã không dùng lại được, kể cả trong cửa sổ của nó.** Máy chủ nhận mã của bước hiện tại
   và một bước mỗi phía, đủ cho đồng hồ điện thoại lệch 30 giây, và giữ `lastStep`: bước của mã
   đúng gần nhất. Mã chỉ được nhận khi bước của nó **lớn hơn** `lastStep`, và phép so ấy nằm
   trong chính câu `UPDATE` ghi bước mới, nên hai lượt đua cùng một mã thì đúng một lượt thắng
   (RFC 6238 §5.2). Một mã bị nhìn trộm qua vai không mở được phiên thứ hai.
5. **Mười mã dự phòng, mỗi mã một lần.** Mất điện thoại không được là mất tài khoản. Mỗi mã 10
   ký tự từ bảng chữ không lẫn được với nhau, dạng `xxxxx-xxxxx` (≈ 49 bit), lưu bằng HMAC-SHA256
   dưới một khoá con khác của `MFA_KEY`, nên rò cơ sở dữ liệu không dò ngược được mã nào. Dùng
   một mã là gạch nó trong chính câu lệnh kiểm nó, ghi audit, và thư báo cho chủ biết còn bao
   nhiêu mã. Sắp hết thì tạo bộ mới ở Cài đặt sau khi đưa một mã đang dùng được; bộ mới xoá bộ cũ.
6. **Sai mã có khoá riêng, giữ ở Postgres.** Sai `MFA_LOCK_AFTER` (5) lần liên tiếp thì bước mã
   của tài khoản ấy khoá `MFA_LOCK_MINUTES` (15) phút: trả `429 MFA_LOCKED` mà không kiểm mã,
   ghi audit, và gửi thư cho chủ — tới được bước mã nghĩa là **mật khẩu đã lộ**, và người cần biết
   điều ấy trước tiên là chủ của nó. Khác khoá mật khẩu ở §7.2 lớp 3, đếm này nằm trên chính
   dòng `UserMfa` chứ không ở Redis: bước mã là cửa cuối cùng, nên Redis vắng thì nó không được
   tạm mở. Cửa nào nhận mã cũng đếm thêm hạn mức `mfa` theo IP (§7.2 lớp 2).
7. **`ADMIN` đặt lại cho người khác, không cho chính mình.** Đặt lại xoá khoá, mã dự phòng và
   đếm sai, đóng mọi phiên của người ấy, ghi audit kèm người bấm, và gửi thư cho chủ; lần đăng
   nhập sau là lần ghi danh. Tự đặt lại cho mình là đường để một phiên bị chiếm gỡ yếu tố thứ
   hai rồi ghi danh điện thoại của kẻ chiếm, nên trả `SELF_ACCOUNT` như khoá hay hạ vai chính
   mình. Đổi điện thoại thì chuyển tài khoản ngay trong ứng dụng xác thực, hoặc nhờ một `ADMIN`
   khác đặt lại.
8. **Cửa thoát hiểm nằm trên VPS, và chỉ dành cho `ADMIN` cuối cùng.** `ADMIN` duy nhất mất cả điện thoại lẫn mã dự phòng thì không
   còn ai bấm đặt lại. `deploy/mfa-reset.sh <email>` chạy trên VPS — nơi vốn đọc được cả cơ sở
   dữ liệu — và trong một giao dịch xoá khoá, mã dự phòng và đếm sai, đóng mọi phiên, ghi dòng audit với người
   làm để trống và `meta` ghi `console`. Nó chỉ chạm cơ sở dữ liệu, nên thiếu hai việc của nút ở luật 7: không cắt vé access đã cấp — vé ấy sống tới hết `JWT_ACCESS_TTL` (mặc định 15 phút) —, và không gửi thư cho chủ. Còn một `ADMIN` khác đăng nhập được thì dùng nút ấy.

### 9.5 Nghỉ phép

`LeaveType` khai từng loại: phép năm, nghỉ ốm, nghỉ không lương, nghỉ chế độ. Mỗi loại mang
**có trả lương hay không**, số ngày được hưởng một năm, và trần chuyển sang năm sau.

`LeaveBalance` giữ **một dòng mỗi người mỗi loại mỗi năm**: số ngày được hưởng (`entitled`),
chuyển từ năm trước (`carriedOver`), đã nghỉ (`taken`), đang chờ (`pending`), và phần đã chuyển
sang năm sau (`carriedOut`). Không tính lại từ đầu mỗi lần hỏi — một phép cộng trên cả lịch sử là
thứ chậm dần đều theo tuổi hệ thống.

`Request` đi qua máy trạng thái `PENDING → APPROVED | REJECTED | CANCELLED`: đơn sinh thẳng ở
`PENDING`, và chỉ huỷ được khi còn `PENDING`. `DRAFT` còn trong enum nhưng không đường nào ghi nó.

**Một đơn nghỉ chỉ bị trừ ngày làm việc.** Ngày làm việc của một người là ngày mà lịch của bảng
công (§9.8) gọi là `WORKDAY` với pháp nhân của người ấy: không phải thứ Bảy, không phải Chủ nhật,
và không phải ngày lễ — lễ khai cho chính pháp nhân của họ hay lễ chung cả công ty; lễ của một
pháp nhân khác không làm ngày ấy thành ngày nghỉ của họ. Định nghĩa này nằm đúng một chỗ, ở
`TimesheetService`, và cả lượt dựng ngày công lẫn đơn nghỉ đều hỏi nó: một ngày bảng công gọi là
ngày nghỉ mà đơn lại trừ phép là trừ phép cho một ngày không ai phải đi làm. Nghỉ thứ Sáu tới thứ
Hai là **hai** ngày, không phải bốn. Khoảng không chứa ngày làm nào bị từ chối bằng
`LEAVE_NO_WORKING_DAY`. Nửa ngày là 0,5 của một ngày làm, chỉ chọn được một ngày, và ngày ấy phải
là ngày làm — nửa ngày Chủ nhật bị từ chối bằng `HALF_DAY_NOT_WORKING`. Đơn công tác và làm từ xa
không trừ phép nên vẫn đếm ngày lịch.

**Loại phép mang cờ `calendarDays` đếm mọi ngày lịch, kể cả thứ Bảy, Chủ nhật và ngày lễ.** Nghỉ
thai sản là loại như vậy: luật bảo hiểm xã hội tính 180 ngày liên tục, nên đếm theo ngày làm sẽ kéo
nó thành gần chín tháng. Cờ do HR bật cho từng loại trong danh mục; mọi thứ khác — tách theo năm,
giữ chỗ, chốt, trả — giữ nguyên, và nửa ngày của loại ấy chọn được vào bất cứ ngày nào.

**Số tính lúc gửi là số được giữ, chốt và trả.** `Request.days` là tổng ngày làm bị trừ,
`Request.nextYearDays` là phần của năm sau. Khai thêm một ngày lễ sau khi đơn đã gửi không tính
lại đơn ấy: duyệt, từ chối hay huỷ không bao giờ đếm lại theo một lịch đã đổi sau lưng người gửi,
vì con số giữ chỗ và con số trả lại phải là một.

**Đơn vắt qua năm mới tách theo năm.** Mỗi ngày làm trừ vào số dư của **năm dương lịch chứa
ngày ấy**: 30/12 tới 03/01 trừ những ngày tháng Mười Hai vào số dư năm cũ và những ngày tháng
Giêng vào số dư năm mới. Giữ chỗ, chốt và trả đi qua cả hai dòng trong **một giao dịch**, nên
không có lúc nào một năm đã trừ mà năm kia chưa, và năm nào thiếu thì cả đơn bị từ chối. Đơn chạm
tới năm dương lịch thứ ba bị từ chối bằng `LEAVE_SPANS_YEARS`.

**Số dư trừ lúc duyệt, không trừ lúc gửi đơn.** Gửi đơn mà trừ ngay thì một đơn bị từ chối phải
hoàn lại, và mọi phép hoàn lại đều là chỗ để lệch. Nhưng **số dư phải được giữ chỗ** lúc gửi,
nếu không một người gửi ba đơn chồng nhau sẽ được duyệt cả ba. Nên `pending` giữ phần đang chờ,
`taken` phần đã duyệt, và phép kiểm trên từng năm đơn chạm tới là
`entitled + carriedOver - taken - pending - carriedOut >= xin`, kiểm và giữ trong cùng một câu
lệnh.

**Loại không lương không bị số dư chặn.** Loại `paid = false` vẫn ghi `pending` lúc gửi và
`taken` lúc duyệt vào dòng của năm, để biết một năm ai đã nghỉ không lương bao nhiêu, nhưng không
bao giờ trả `LEAVE_BALANCE_SHORT`: nghỉ không lương là thoả thuận với người duyệt (Điều 115 Bộ
luật Lao động 2019), không phải một quỹ ngày tích luỹ. Nó không có "số còn lại", nên nó không hiện
trong số dư phép, và chỗ số dư sau khi duyệt của nó ghi *không trừ số dư*.

**Số dư của một năm ra đời theo hai đường, và cả hai đi qua cùng một câu lệnh.**

1. **Job 00:05 ngày 01/01 theo `APP_TIMEZONE`** tạo dòng của năm mới cho mọi người còn làm việc
   ngày ấy × mọi loại đang dùng, với `daysPerYear` của loại — chia theo phần còn lại của năm khi
   đó là năm vào làm (§9.14) — rồi **đóng năm cũ**: phần chuyển là
   `min(carryOverMax, số còn lại)`, số còn lại coi đơn đang chờ là đã tiêu; phần ấy ghi vào
   `carriedOut` của dòng năm cũ, cộng vào `carriedOver` của dòng năm mới, và dòng năm cũ mang
   `closedAt`. Dòng đã có thì bỏ qua, năm đã đóng không đóng lần hai, nên chạy lại không đổi gì —
   đúng thứ một job giao ít nhất một lần cần (§9.9 luật 5).
2. **Theo nhu cầu**: gửi đơn vào một (người, loại, năm) chưa có dòng — loại khai sau ngày vào làm,
   năm sau khi tháng Mười Hai chưa hết, máy chủ tắt đúng đêm giao thừa — thì dòng ấy tạo ngay
   trong giao dịch gửi đơn, cùng công thức. Năm ấy đã bắt đầu thì năm trước nó đóng luôn lúc đó;
   năm ấy chưa tới thì dòng ra đời với `carriedOver = 0` và job ngày 01/01 cộng phần chuyển vào
   chính dòng ấy. Mỗi năm cũ chỉ đóng một lần, nên phần chuyển không bao giờ bị cộng hai lần.

Năm đã đóng vẫn nhận đơn cho ngày của chính nó — người quên xin cho 30/12 vẫn xin được trong
tháng Giêng — nhưng `carriedOut` đứng trong phép kiểm, nên một ngày đã chuyển sang năm mới không
tiêu được lần nữa ở năm cũ.

**Đơn chồng ngày bị chặn ở tầng dữ liệu**, bằng ràng buộc loại trừ trên các nửa ngày, chứ không
chỉ kiểm trong code — hai request song song thì phép kiểm trong code cho qua cả hai. Mỗi ngày là
hai ô, sáng và chiều: đơn cả ngày, hay đơn nửa ngày không nói buổi nào, giữ cả hai ô, nên buổi sáng
và buổi chiều của một ngày là hai đơn đứng cạnh nhau được, còn hai đơn cùng buổi nhận `LEAVE_OVERLAP`.

Một ngày nghỉ đã duyệt **ghi vào `AttendanceDay`** của ngày đó với trạng thái tương ứng, nên
bảng công và bảng lương không phải hỏi hai nguồn rồi tự hoà giải. Hai nửa của một ngày cùng đã
duyệt là một ngày `LEAVE`, và bảng lương tính mỗi nửa là 0,5 ngày của loại phép của nó.

**Người gửi thấy đúng con số server sẽ trừ.** Biểu mẫu hỏi `GET /leave-days` cho khoảng đang
chọn và hiện số ngày làm bị trừ, tách theo năm khi đơn vắt năm, kèm số còn lại của từng năm sau
đơn. Trình duyệt không tự đếm lịch: lịch ấy có ngày lễ của pháp nhân mà nó không biết, và hai
chỗ đếm là hai con số sẽ lệch. Hộp duyệt và trang một đơn hiện số dư của cả hai năm cho đơn vắt
năm. Khi chưa khai loại phép nào, chỗ ô chọn loại là một dải báo *chưa có loại phép, hỏi phòng
nhân sự* chứ không phải một danh sách mở ra rỗng, và sổ đơn từ của `HR` · `ADMIN` mở đầu bằng
một dải báo dẫn tới danh mục *Loại phép*: không có loại nào thì không ai xin nghỉ được.

**Hộp xin nghỉ mở sẵn ở ngày làm việc kế tiếp.** Ngày mặc định là ngày làm việc gần nhất kể từ hôm
nay theo lịch của chính người gửi, do `GET /leave-days/next` trả bằng đúng hàm `workdays` mà phép
đếm dùng, với *hôm nay* là ngày nghiệp vụ của server (§9.8). Lấy hôm nay làm mặc định thì mở hộp
vào Chủ nhật hay ngày lễ là mở ra một ô đỏ `LEAVE_NO_WORKING_DAY` trước khi người dùng chọn gì.
Không hỏi được server thì hộp mở ở hôm nay như cũ.

### 9.6 Lương

**Lương là dữ liệu có thời hạn, không phải một ô để sửa đè.** `CompensationRecord` mang
`effectiveFrom` và không bao giờ bị sửa tại chỗ: tăng lương là **thêm một dòng**. Phiếu lương
tháng Ba phải tính bằng mức của tháng Ba kể cả khi tháng Tư đã tăng, và cách duy nhất giữ được
điều đó sau hai năm là không bao giờ đánh mất mức cũ.

Mỗi dòng giữ: lương cơ bản, **lương đóng bảo hiểm** (khác lương cơ bản ở rất nhiều nơi), phụ
cấp cố định, và lý do thay đổi.

**Mọi đường ghi lương đi qua một cửa.** Sửa lẻ ở `/compensation`, tăng hàng loạt, mức đầu tiên
lúc nhận việc và mức đầu tiên lúc nhập file đều ghi qua `CompensationService`, nên chịu cùng một
bộ luật: chỉ `ADMIN` và `HR` ghi lương, không ai ghi lương của chính mình (§9.4), và mỗi mức ghi
cho một người để lại một dòng `pay.create` mang `from` và `to` (§9.24 luật 4); tăng hàng loạt để
lại một dòng cho cả lô (§9.18 mục 6). Một đường ghi lương đi vòng cửa ấy là một đường không có
luật nào: nhận việc cho chính hồ sơ của mình với ngày vào làm tháng sau là tự đặt lương mình, và
kỳ lương sau đọc đúng con số ấy.

**Phụ cấp chọn từ danh mục, và dòng lương chép lại luật của nó.** Bàn lương nuôi `AllowanceType`
trên màn `Phụ cấp` (§9.15). Ghi một mốc lương thì mỗi khoản phụ cấp chọn một loại, và
`CompensationAllowance` **chép mã, nhãn, cờ chịu thuế, cờ đóng BHXH và mức miễn thuế** của loại
ấy vào chính nó — cùng lý do `Payslip` chép tài khoản ngân hàng: sửa luật của một loại về sau
không được lặng lẽ đổi lương của những tháng đã tính. D02-LT xếp phụ cấp vào cột theo đúng cột
khai trên loại, không theo thứ tự mã.

**Kỳ lương và lượt chạy tách nhau.** `PayrollPeriod` là tháng lương của **một pháp nhân**, có
trạng thái `OPEN → LOCKED → PAID`. `PayrollRun` là **một lần tính**, và một kỳ có thể có nhiều
lượt: chạy nháp, xem, sửa, chạy lại, bỏ. Chỉ khi kỳ `LOCKED` thì phiếu mới là bản chính thức.

**Mỗi kỳ là một pháp nhân trong một tháng; không có kỳ chung cả công ty.** Lương, BHXH, thuế TNCN
và chuyển khoản đều đi theo bên đứng tên hợp đồng. Một kỳ gộp hai pháp nhân là một file ngân hàng
trộn hai tài khoản trả và một lần chốt khoá chung hai bên; một kỳ chung chồng lên kỳ riêng của cùng
tháng thì một người có hai phiếu. Công ty một pháp nhân thì trang kỳ lương không hỏi, kỳ nhận pháp
nhân duy nhất đang dùng; từ hai pháp nhân trở lên thì phải chọn, thiếu thì `LEGAL_ENTITY_REQUIRED`.

**Mỗi pháp nhân mỗi lúc một kỳ mở, và tháng chỉ đi tới.** Mở kỳ bị từ chối khi pháp nhân ấy còn
một kỳ `OPEN` (`PERIOD_STILL_OPEN`), hoặc khi tháng xin mở không đứng sau tháng của kỳ mới nhất
(`PERIOD_OUT_OF_ORDER`). Lượt nào chạy cũng mang vào phiếu các khoản truy lĩnh và tạm ứng đang
chờ, nên hai kỳ cùng mở là hai phiếu cùng mang một khoản, và lần chốt thứ hai trả hoặc trừ nó
thêm một lần. Phép kiểm khoá dòng pháp nhân trong chính giao dịch tạo kỳ, nên hai người bấm cùng
lúc không cùng lọt.

**Kỳ đi theo lịch thật: mở khi tháng đã bắt đầu, chốt khi tháng đã hết.** Mở kỳ của một tháng chưa
tới trả `PERIOD_NOT_STARTED`; chốt một kỳ mà ngày cuối chưa qua, tính theo ngày nghiệp vụ của server
(§9.8), trả `PERIOD_NOT_ENDED`. Lượt nháp giữa tháng vẫn chạy được để xem trước, chỉ phiếu là phải
đợi tới lúc chốt. Thiếu hai luật này thì một kỳ chốt sớm đóng băng đầu vào của chính những ngày chưa
diễn ra: mọi lượt chấm công sau lúc chốt rơi vào `CLOSED_PERIOD` (§9.8) và bảng công đứng yên ở ngày
chốt — production gặp đúng như vậy ngày 13/10/2026, khi kỳ 10 và kỳ 11/2026 cùng được chốt rồi đánh
dấu đã trả. Đánh đổi: công ty trả lương trước cuối tháng không dùng được kỳ theo tháng lịch; kỳ có
ngày cắt riêng nằm ngoài phạm vi.

**Mỗi kỳ mỗi lúc một lượt chạy.** Bấm chạy khi kỳ đang có lượt chạy trả `PERIOD_RUN_IN_PROGRESS`.
Lượt thưởng và lượt chốt cuối lấy phiếu thường làm nền thuế (§9.18 mục 8, 9); chạy song song với
một lượt thường là tính trên một nền đang bị thay.

**Nền hay đầu vào đổi thì lượt đã xong cũ.** Một lượt thường xong thì mọi lượt thưởng và chốt
cuối đã `DONE` của kỳ quay về `DRAFT`, và nạp lại số tiền của một lượt thưởng hay chốt cuối đã
`DONE` đưa chính lượt ấy về `DRAFT`: phiếu bỏ, đầu vào là bản đang giữ, `PayrollRun.failure` ghi
`RUN_BASE_CHANGED`, và trang kỳ hiện câu ấy ngay dưới lượt. Tạo lượt và nạp số tiền chỉ nhận ở kỳ
còn mở, dưới cùng khoá dòng kỳ mà chạy, huỷ và chốt dùng: kỳ không còn mở trả `PERIOD_NOT_OPEN`,
lượt đang chạy `RUN_ALREADY_RUNNING`, lượt đã huỷ `RUN_DISCARDED`.

**Bỏ một lượt.** *Huỷ lượt* đưa một lượt `DRAFT`, `DONE` hay `FAILED` của kỳ còn mở sang
`DISCARDED` và xoá phiếu của nó; lượt đang chạy hay kỳ đã chốt thì từ chối. `DISCARDED` là trạng
thái cuối: không chạy lại được (`RUN_DISCARDED`), và chọn phiếu, tổng kỳ, chốt đều bỏ qua nó. Bỏ
một lượt thường đã `DONE` thì mọi lượt `DONE` khác của kỳ quay về `DRAFT` với `RUN_BASE_CHANGED`:
tạm ứng và truy lĩnh của kỳ trỏ vào phiếu của lượt thường xong sau cùng, phiếu ấy mất thì chỉ một
lượt thường chạy lại mới trỏ được cho đúng.

**Chốt khi mọi lượt đã xong.** Chốt bị từ chối khi lượt thường mới nhất chưa bỏ mà chưa `DONE`,
hoặc còn lượt thưởng hay chốt cuối chưa `DONE` mà chưa bỏ: `RUN_BASE_CHANGED` khi lượt ấy quay về
nháp vì nền đổi, `PERIOD_RUNS_UNFINISHED` cho mọi trường hợp khác. Thiếu luật này thì chốt lặng lẽ
phát một lượt cũ hơn lượt vừa hỏng, và một lượt thưởng còn nháp thì không ai được trả mà không ai
hay.

**Mỗi người mỗi tháng đúng một phiếu thường.** Đổi pháp nhân giữa tháng đặt được một người vào
lượt thường của cả hai pháp nhân. Chốt bỏ qua người đã có phiếu thường phát ra cho cùng tháng ở
một kỳ khác, và danh sách kiểm báo trước số người ấy (`PAID_ELSEWHERE`). Chiều ngược lại cũng báo:
người kỳ này phải tính, đã có mức lương, mà chưa có phiếu trong lượt thường nào đã xong — vào làm
hay chuyển tới sau lượt cuối (`NOT_IN_RUN`). Chia lương tháng chuyển theo số ngày ở từng pháp nhân
cần lịch sử pháp nhân theo ngày và nằm ngoài phạm vi: người ấy nhận đủ tháng ở kỳ chốt trước.

**Chống trùng nằm trên dòng dữ liệu, không trên tài khoản.** Mọi khoá đặt trên dòng pháp nhân, dòng
kỳ và dòng lượt, nên `ADMIN` với `PAYROLL`, hay hai tài khoản `PAYROLL`, bấm cùng lúc đều gặp đúng
một luật: lượt đã có người nhận thì người sau nhận `RUN_ALREADY_RUNNING`, kỳ đã chốt thì
`PERIOD_NOT_OPEN`, chốt khi đang chạy thì `PERIOD_RUN_IN_PROGRESS`, hai người mở cùng một tháng thì
`PERIOD_TAKEN`.

**Lượt không chạy được thì nói vì sao, ngay lúc bấm.** Bấm chạy thì hệ kiểm trước những gì chắc chắn
làm lượt hỏng — kỳ không còn mở, một người sẽ được tính mà pháp nhân của họ thiếu chính sách hiệu
lực (§9.7) — và trả mã lỗi cho người bấm, không xếp hàng một việc không thể xong. Lượt vẫn hỏng khi
đang chạy thì `PayrollRun.failure` giữ mã lỗi, và trang kỳ hiện câu của mã ấy ngay dưới lượt, kèm
đường tới chỗ sửa: thiếu chính sách thì nút mở trang chính sách lương. Một lượt chỉ ghi *Hỏng* là
một lượt người ta bấm lại mãi mà không biết phải sửa gì.

**Chốt kỳ đóng băng đầu vào.** Sau khi `LOCKED`, một lượt chấm công gửi muộn hoặc một đơn nghỉ
duyệt muộn **không** đổi phiếu đã phát. Lượt chấm công cho một ngày của kỳ đã chốt không tự vào
bảng công mà chờ HR duyệt (§9.8); duyệt rồi nó chỉ sửa bảng công của ngày ấy. Khoản chênh, nếu có,
vào kỳ sau như một khoản truy lĩnh (`RetroAdjustment`), và đường sinh ra khoản ấy là khiếu nại
phiếu lương (§9.17 mục 11), không phải lần duyệt. Không có luật này thì con số đã gửi cho nhân viên
có thể tự đổi sau lưng họ.

**Nơi nhận tiền cũng là đầu vào.** Lúc chốt, `Payslip` chép `bankName` và `bankAccount` của
người đó vào chính nó, và file trả ngân hàng đọc bản chép ấy chứ không đọc hồ sơ nhân viên.
Thiếu bản chép này thì một đơn đổi tài khoản duyệt trong khoảng giữa lúc chốt và lúc chuyển
tiền sẽ đổi nơi nhận của một kỳ đã phát phiếu — đúng thứ §9.17 mục 6 cấm, mà cấm ở tầng không
ai nhìn thấy: số tiền trên phiếu vẫn đúng từng đồng, chỉ có người nhận là khác.

**Thực lĩnh không bao giờ âm.** Khoản trừ có thể vượt thu nhập: tháng mới có một ngày công mà số ngày
nghỉ chưa tới ngưỡng miễn đóng (§9.7) thì bảo hiểm vẫn trừ đủ trên lương đóng bảo hiểm, và một phiếu
âm đi thẳng vào file ngân hàng thành một dòng chuyển tiền âm. Nên `calculate()` ghi phần âm thành
dòng thông tin `CARRY_OUT` mang **số dương** — dòng phiếu không bao giờ âm, §9.22.4 — để
`deductionsTotal` chỉ giữ phần kỳ này thực trừ được và thực lĩnh về 0, còn phiếu vẫn kể đủ từng
khoản trừ. Chủ repo chốt 18/10: phần âm **chuyển sang kỳ sau**. Lúc chốt, mỗi phiếu có `CARRY_OUT`
sinh một `RetroAdjustment` mã `CARRY` mang đúng số ấy, và lượt thường kế tiếp của người đó trừ nó **sau
thuế** thành dòng `RETRO_CARRY`, như trừ tạm ứng — bảo hiểm đã được trừ khỏi thu nhập chịu thuế của
kỳ trước, trừ lần nữa là giảm thuế hai lần. Chốt kỳ sau đánh dấu nó `APPLIED` như mọi khoản truy
lĩnh; kỳ sau vẫn âm thì phần âm mới lại chuyển tiếp. Người nghỉ trong kỳ (`leaveDate` không qua
`endDate`) không có kỳ sau để chuyển: phiếu thường lẫn phiếu chốt cuối của họ giữ số âm (còn nợ, như
tài sản không trả) để HR thu theo đường riêng, chứ không để lại một khoản `CARRY` không kỳ nào trừ.
Danh sách kiểm có mục `NEGATIVE_NET` đếm phiếu của kỳ có phần âm, nên chốt đòi người chốt nhận nó
như các mục mở khác; file ngân hàng chỉ ghi phiếu thực lĩnh lớn hơn 0, còn file hạch toán thêm cột
phần đã chuyển kỳ. Lượt thường chỉ gồm người đã có mức lương hiệu lực trong kỳ: người chưa có không
phải lượt hỏng mà là mục `NO_COMPENSATION` của danh sách kiểm.

`Payslip` giữ tổng; `PayslipLine` giữ từng khoản, mỗi khoản một dòng với mã, nhãn và số tiền,
phân loại thành khoản cộng và khoản trừ. **Không nhét vào một ô JSON**: câu hỏi "quý này trả
bao nhiêu tiền tăng ca toàn công ty" phải trả lời được bằng một phép gộp SQL.

Tiền lưu bằng **số nguyên đơn vị đồng**, không dùng dấu phẩy động. `Decimal` của Postgres cho
cột tổng.

### 9.7 Thuế và bảo hiểm là dữ liệu, không phải hằng số trong code

Đây là chỗ §4.9 áp dụng mạnh nhất, vì các con số này **đổi theo nghị quyết**, không theo ý
người viết code. Mức giảm trừ gia cảnh vừa tăng 40% từ 01/01/2026 theo Nghị quyết
110/2025/UBTVQH15 — **15.500.000 đ/tháng** cho bản thân và **6.200.000 đ** mỗi người phụ thuộc,
thay cho 11 triệu và 4,4 triệu. Một hệ gõ 11.000.000 vào một hàm sẽ trả sai lương cho cả công
ty vào đúng kỳ đầu năm, và không ai biết cho tới khi có người khiếu nại.

Nên hai bảng, cả hai có `effectiveFrom`:

- `PayrollPolicy` — giảm trừ bản thân, giảm trừ người phụ thuộc, tỷ lệ BHXH **8%**, BHYT
  **1,5%**, BHTN **1%** phía người lao động, tỷ lệ phía công ty, **trần đóng bằng 20 lần mức
  tham chiếu**, ngày công chuẩn mỗi tháng, hệ số tăng ca, và **ngưỡng ngày không lương miễn
  đóng**.
- `TaxBracket` — biểu thuế luỹ tiến từng phần, mỗi bậc một dòng.

**Số 2026, tra ngày 20/09/2026, kèm nguồn.** Đây là bảng phải đối chiếu lại mỗi khi có nghị
quyết mới; đừng tin trí nhớ của ai, kể cả của người viết chỗ này.

| Đại lượng | Giá trị | Văn bản |
|---|---|---|
| Giảm trừ bản thân | **15.500.000 đ/tháng** từ 01/01/2026 | Nghị quyết 110/2025/UBTVQH15 |
| Giảm trừ người phụ thuộc | **6.200.000 đ/tháng** | như trên |
| Biểu thuế | **5 bậc: 5% · 10% · 20% · 30% · 35%** tại các mốc 10 / 30 / 60 / 100 triệu | Luật Thuế TNCN 2025, áp dụng cho kỳ tính thuế từ 01/01/2026 |
| Người lao động đóng | BHXH **8%**, BHYT **1,5%**, BHTN **1%** | Luật BHXH 2024 |
| Công ty đóng | BHXH **17,5%** (14 hưu trí + 3 ốm đau thai sản + 0,5 tai nạn lao động), BHYT **3%**, BHTN **1%** | như trên |
| Mức tham chiếu | **2.340.000 đ** đến 30/06/2026, **2.530.000 đ** từ 01/07/2026 | Nghị định 73/2024/NĐ-CP và bản thay thế |
| Trần đóng BHXH/BHYT | 20 × mức tham chiếu: **46,8 tr** rồi **50,6 tr** | như trên |
| Lương tối thiểu vùng I | **5.310.000 đ** từ 01/01/2026 | Nghị định 293/2025/NĐ-CP |

**Mức tham chiếu đổi giữa năm, và đó là bài kiểm cho chính thiết kế này.** Một hệ gõ 2.340.000
vào hằng số sẽ trả sai bảo hiểm cho nửa sau của năm. Ở đây nó là **hai dòng `PayrollPolicy`**,
một hiệu lực 01/01 và một hiệu lực 01/07, và phép tính hỏi chính sách tại **ngày cuối kỳ** —
nên kỳ tháng Sáu tự lấy trần 46,8 triệu còn kỳ tháng Bảy tự lấy 50,6 triệu, không ai phải nhớ.

**Chính sách đi theo pháp nhân của người được tính.** Mỗi dòng `PayrollPolicy` gắn một pháp nhân
hoặc để trống cho cả công ty. Mỗi người được tính bằng dòng hiệu lực tại ngày cuối kỳ của pháp nhân
mình, không có mới tới dòng chung, và `Payslip.policyId` ghi dòng đã dùng. Trang chính sách tạo dòng
mới theo pháp nhân của dòng đang hiệu lực. Lượt thưởng, lượt chốt cuối và bảng quyết toán dùng cùng
luật. Một người mà cả pháp nhân của họ lẫn dòng chung đều không có dòng hiệu lực thì cả lượt không
chạy (§9.6): tính thiếu một người là phát một bảng lương sai.

**Cách kiểm một biểu thuế mà không cần tin ai.** Cơ quan thuế công bố kèm **công thức rút gọn**
cho từng bậc — bậc 5 là `35% × TNTT − 14,5 triệu`. Hai phép kiểm độc lập rơi ra từ đó, và bộ
test dùng cả hai:

1. **Liên tục tại mọi ranh giới**: giá trị bậc dưới tại mốc phải bằng giá trị bậc trên tại
   chính mốc đó. Sai một thuế suất là gãy ngay, ví dụ `10%×30 − 0,5 = 20%×30 − 3,5 = 2,5tr`.
2. **Khớp với công thức rút gọn** ở vài điểm bất kỳ. Phép cộng từng lát của hàm luỹ tiến và
   phép trừ một lần của công thức rút gọn là hai đường tính khác nhau cho cùng một con số.

**Tháng không đi làm thì không đóng bảo hiểm, và đó là một cột chứ không phải một số trong
hàm.** Luật BHXH miễn đóng cho tháng người lao động **không làm việc và không hưởng lương từ
14 ngày làm việc trở lên**. Bỏ quy tắc này thì phiếu lương của người nghỉ không lương cả tháng
ra **thực nhận âm**: thu nhập bằng 0 mà vẫn trừ 10,5% của lương đóng bảo hiểm. Con số 14 nằm ở
`PayrollPolicy.noContributionUnpaidDays` vì nó do luật đặt, và ngày luật đổi thì thêm một dòng
chính sách là xong. Ngày đếm vào ngưỡng là ngày vắng và ngày nghỉ không lương trong bảng công,
cộng **mọi ngày làm việc của kỳ (§9.5) trước `hireDate` hay sau `leaveDate`**: người vào làm ngày 20
hay có ngày làm cuối là mùng 3 không làm việc, không hưởng lương ở những ngày ấy, và bảng công
không có dòng nào cho chúng (§9.8). Phiếu ghi đúng tổng ấy ở `unpaidDays`.

Phép tính lương **luôn hỏi chính sách có hiệu lực tại ngày cuối kỳ**, không hỏi "chính sách hiện
tại". Tính lại một kỳ cũ vì thế ra đúng con số cũ. Bảng quyết toán năm hỏi dòng hiệu lực ngày
31/12 và tính trên **biểu năm** của nó: mỗi mốc của biểu tháng nhân 12 — 120 / 360 / 720 / 1.200
triệu —, thuế suất giữ nguyên (Luật Thuế TNCN). Áp biểu tháng lên tổng cả năm là đẩy thu nhập lên
bậc trên: 5 triệu tính thuế mỗi tháng bị khấu trừ 3 triệu cả năm, mà bảng lại báo phải nộp 8,5 triệu.

### 9.8 Từ lượt chấm công thành ngày công

`AttendanceRecord` là sự kiện thô: người này quẹt mặt lúc này ở máy này. Bảng lương cần thứ
khác hẳn: **ngày này người này làm bao nhiêu phút, muộn bao nhiêu, tăng ca bao nhiêu**.

`AttendanceDay` giữ đúng thứ ấy, một dòng mỗi người mỗi ngày: giờ vào đầu, giờ ra cuối, phút
làm việc, phút muộn, phút về sớm, phút tăng ca, trạng thái (`WORKED`, `LEAVE`, `HOLIDAY`,
`ABSENT`, `WEEKEND`), và ca áp dụng.

**Một bảng, hai việc, và đó là lý do nó đáng có.** Nó vừa là đầu vào của bảng lương, vừa là thứ
chữa chỗ gãy ở §9.2: báo cáo đọc **ba mươi nghìn dòng một ngày** thay vì một triệu tám trăm
nghìn lượt quẹt.

Dựng bằng một job chạy đêm cho ngày hôm trước, cộng một lượt dựng lại theo yêu cầu khi có sửa
chữa thủ công. **Ngày hôm nay không nằm trong bảng** — nó tính trực tiếp từ lượt quẹt, vì hôm
nay còn đang diễn ra và một dòng tổng kết giữa chừng là một dòng sai.

Sửa tay được, nhưng **phải để lại vết**: `AttendanceDay` mang `adjustedById`, `adjustReason`, `adjustedAt`, và giữ `measuredMinutes` máy đo.
Một bảng công mà HR sửa được không dấu vết thì không dùng để trả lương được.

**Một múi giờ cho cả hệ, và dashboard vẽ theo đúng múi ấy.** Server, cơ sở dữ liệu và đồng hồ
kiosk đều giữ UTC; `APP_TIMEZONE` (mặc định `Asia/Ho_Chi_Minh`) quyết định mọi ranh giới ngày ở
backend. Dashboard vẽ mọi giờ và mọi ngày theo **cùng múi ấy**, không theo máy chủ render và không
theo trình duyệt: Vercel chạy UTC, nên một trang để thư viện tự đoán múi giờ hiện mỗi lượt quẹt
lệch bảy tiếng so với chính màn hình kiosk (gặp 25/09 trên production). Frontend đọc
`NEXT_PUBLIC_APP_TIMEZONE`, giá trị phải bằng `APP_TIMEZONE` của backend; thiếu thì cả hai cùng
rơi về `Asia/Ho_Chi_Minh`. Compose chuyển `APP_TIMEZONE` vào `api`, không chỉ vào container sao lưu.

**"Hôm nay" và "tháng này" là của công ty ở mọi tầng.** Backend lấy ngày bằng `localDay` /
`dayWindow` theo `APP_TIMEZONE`; SQL không dùng `CURRENT_DATE` hay `::date` trên cột thời điểm mà
nhận ngày đã tính từ tầng trên, hoặc đổi cột qua `AT TIME ZONE 'UTC' AT TIME ZONE <zone>`. Mọi lịch
lặp của BullMQ mang `tz: APP_TIMEZONE`, nên lời nhắc "buổi sáng" tới lúc sáng. Dashboard có đúng một
bộ hàm ngày — hôm nay, đầu tháng, khoảng của một ngày — tính theo múi của công ty; một giá trị chỉ
có ngày (ngày sinh, ngày vào làm) dựng thành trưa UTC để không trình duyệt nào đẩy nó lùi một hôm,
và file dựng ngay trong trình duyệt ghi giờ theo múi công ty chứ không ghi chuỗi ISO UTC.

**Server không tin một mốc giờ vô lý.** Mọi lượt quẹt lưu thêm `receivedAt`, giờ server nhận. Một
lượt mang `ts` trước năm 2020 hay đi trước giờ nhận quá một ngày thì được lưu với cờ **giờ nghi
vấn** và không xếp vào ngày nào: bảng công bỏ qua nó và danh sách ngoại lệ hôm nay đưa nó cho HR
sửa tay, kèm `receivedAt` làm gợi ý. Độ lệch đồng hồ của kiosk là một con số server biết: mỗi
heartbeat sống cho `ts − receivedAt`, `Device.clockSkewMs` giữ nó, và trang Thiết bị báo khi lệch
quá hai phút. Lượt giờ nghi vấn vào ngoại lệ hôm nay theo **lúc nó tới**, mỗi người một dòng, và
đứng trước "chưa quẹt" hay "quẹt muộn" vì đồng hồ hỏng thường là chính nguyên nhân; bộ lọc của nó
trên danh sách lượt quẹt đọc khoảng ngày theo lúc tới; bảng tổng tháng và số đếm hôm nay không tính
nó.

**Lượt chấm công chỉ được nhận từ cửa đang giữ người ấy.** Vé của một kiosk (§7.3) là thứ duy nhất
server dựa vào để tin một lượt quẹt, và chừng nào E13-T3 chưa mã hoá flash thì vé ấy đọc trộm được.
Kẻ cầm một vé lọt ra ghi được lượt cho bất kỳ ai, vào ngày bất kỳ. Lớp chặn đầu là cặp máy–người
của §7.5: một lượt chỉ được lưu khi cửa gửi nó đang giữ người ấy, tức cặp ở `ASSIGNED`, `ENROLLED`
hay `RETAKE`, hoặc ở `REVOKED` mà lúc gỡ (`revokedAt`) đến **sau** giờ của chính lượt ấy — máy mất
mạng vẫn chấm công thật cho người bị gỡ chừng nào nó chưa nghe lệnh gỡ. `ASSIGNED` được nhận vì
máy chụp được lúc mất mạng (§7.5), và lượt chấm công đầu tiên có thể tới trước bản báo mẫu. Lượt
có giờ nghi vấn so lúc gỡ với lúc nhận, vì giờ của nó không nói gì. Lượt không qua thì không lưu
dòng nào, chỉ để lại một dòng log, như lượt của một máy đã bị thu hồi.

**Lượt quá hạn hay rơi vào kỳ đã chốt được lưu, nhưng chờ HR duyệt mới được tính.** Cặp máy–người
chặn được người ngoài cửa, không chặn được ngày bịa. Hai loại lượt vì thế mang lý do giữ (`hold`)
và trạng thái duyệt `PENDING`:

| `hold` | Khi nào | Vì sao |
|---|---|---|
| `LATE` | giờ của lượt sớm hơn lúc nhận quá `PUNCH_REVIEW_AFTER_DAYS` (7) ngày | một tuần là mốc §7.5 lấy cho máy mất mạng rồi tự hội tụ, nên một tuần mất mạng vẫn tự vào bảng công; lượt cũ hơn thế hiếm khi thật và đắt nhất khi giả |
| `CLOSED_PERIOD` | ngày của lượt nằm trong một kỳ lương `LOCKED` hay `PAID` của pháp nhân người ấy | chốt kỳ đóng băng đầu vào (§9.6) |

Lượt đang chờ đứng ngoài **mọi** thứ đọc lượt để tính, đúng như lượt giờ nghi vấn: dựng ngày, số
đếm hôm nay, báo cáo, thông báo đã chấm công cho người ấy. Nó vào hộp chờ duyệt của bàn nhân sự
thành hàng đợi *Lượt chấm công* (§9.10): mỗi dòng có người, máy, giờ của lượt, lúc nhận và lý do
giữ, duyệt được từng dòng hay hàng loạt. Hàng đợi này có số đếm trên thanh bên như mọi hàng đợi
khác nhưng **không gọi chuông theo từng lượt**: lượt bị giữ hiếm khi máy chạy bình thường, còn một vé
bị lấy bắn được hàng nghìn lượt, và chuông theo từng lượt thì thành một trận lụt đúng lúc cần đọc
được hộp. Duyệt thì lượt được tính và ngày ấy dựng lại; với kỳ đã chốt, duyệt chỉ sửa bảng công
(§9.6). Từ chối phải kèm lý do, và lượt ở lại danh sách lượt quẹt với
nhãn *Bị từ chối*, không bao giờ được tính. Mỗi quyết định ghi một dòng nhật ký mang người duyệt;
người duyệt không quyết lượt của chính mình, và lượt đã được người khác quyết thì báo lại chứ
không ghi đè (§9.10). Lượt giờ nghi vấn không bị giữ: nó đã đứng ngoài mọi ngày và đi đường ngoại lệ
ở trên.

**Lượt đang bị giữ phải hiện ra ở chỗ người ta nhìn lượt.** Trang *Lượt chấm công* và trang kỳ lương
báo số lượt đang chờ duyệt rơi vào tháng đang xem, kèm lý do giữ và đường sang hàng đợi. Lượt bị giữ
đứng ngoài mọi số đếm, nên thiếu dải báo này thì một bảng lượt dừng ở một ngày mà không nói vì sao —
trông như trang hỏng, trong khi việc phải làm nằm ở hộp chờ duyệt.

Còn hở, nói rõ: kẻ cầm vé vẫn ghi được lượt cho người đang ở cửa ấy, trong bảy ngày gần nhất, vào kỳ
chưa chốt. Chỉ E13-T3 đóng được chỗ ấy.

**Bảng công dựng hằng đêm, và dựng lại khi có lượt quẹt trễ.** Job dựng lúc 00:30 theo
`APP_TIMEZONE` cho ngày hôm qua; một lượt quẹt cho một ngày đã qua, ngày ấy đã dựng hay chưa — kiosk
offline vài hôm, hay lượt về giữa lúc job đêm đang chạy — xếp ngày ấy của người ấy vào hàng dựng
lại, nhiều lượt cho cùng người cùng ngày gộp thành một việc. Ngày HR đã sửa tay thì không bị dựng đè.
Cả hai đi qua hàng đợi, và dựng lại một ngày không đổi gì thì không ghi dòng nào, như mọi job (§9.10).
Ngày trước `hireDate` của một người không có dòng: người chưa vào làm thì không vắng. Lượt dựng lại
mà một bàn giấy bị giới hạn bấm chỉ dựng người của các pháp nhân nó phụ trách (§9.4).

**Nghỉ nửa ngày dời một đầu của ca, không đổi trạng thái ngày.** Một ngày không thể vừa `LEAVE`
vừa `WORKED`, nên đơn nghỉ nửa ngày đã duyệt (`Request.dayPart`) để ngày ở trạng thái máy đo được,
và dời một đầu của ca về **điểm giữa ca**: giờ vào cộng nửa quãng từ giờ vào tới giờ ra, làm tròn
xuống phút — `Shift` không giữ giờ nghỉ trưa, nên đó là ranh giới duy nhất suy được từ ca. Nghỉ
sáng thì giờ phải có mặt là điểm giữa, cộng thời gian ân hạn như mọi ngày; nghỉ chiều thì giờ được
về là điểm giữa. Phút muộn và phút về sớm vì thế chỉ đếm trên nửa ngày phải làm; phút tăng ca vẫn
đo từ giờ ra của ca. Ca 08:00–17:30 có điểm giữa 12:45: nghỉ sáng, quẹt vào 12:55 với 10 phút ân
hạn là không muộn phút nào. Đơn duyệt sau khi ngày ấy đã dựng chỉ dời mốc ca ở lần dựng lại. Cả
hai nửa của một ngày đều là phép đã duyệt thì ngày ấy là `LEAVE` (§9.5), như một đơn cả ngày: ngày
đã dựng thành vắng, không lượt quẹt, thì lần duyệt nửa thứ hai đổi nó ngay.

**Ca qua nửa đêm chưa có thiết kế.** Ca có giờ ra không đứng sau giờ vào bị từ chối lúc tạo, và lúc
sửa giờ, bằng `SHIFT_CROSSES_MIDNIGHT`: mọi phép tính ở trên đặt cả ca vào một ngày lịch, nên một ca
22:00–06:00 có giờ ra rơi sang ngày hôm sau và phút muộn, về sớm, tăng ca đều sai. Ca đêm — ngày
nào sở hữu ca, lượt quẹt sau nửa đêm thuộc ngày nào, phụ cấp làm đêm — là phần thiết kế còn mở; một
ca như thế có sẵn trong dữ liệu vẫn đổi được tên, ân hạn và trạng thái dùng.

### 9.9 Truy vấn khi số nhân viên lên hàng chục nghìn

Sáu luật, mỗi luật chữa một chỗ gãy cụ thể.

**1. Không bao giờ gom ở Node.** Mọi con số tổng hợp đi bằng `groupBy` hoặc SQL gộp. Luật này
tồn tại vì §9.2 cho thấy chính hệ này đã vi phạm nó, và cái giá đo được ngày 20/09 trên
**5.002 nhân viên với 300.001 lượt quẹt một tháng**: gom ở Node mất **3.245 ms** và kéo heap từ
15 lên **586 MB**; gộp ở Postgres mất **82 ms** và heap nhích 3 MB. Nhanh hơn **40 lần**, và
chỗ khác biệt thật không phải tốc độ mà là bộ nhớ — nhân tuyến tính lên 30.000 nhân viên thì
cách cũ cần ~3,5 GB heap cho một báo cáo, tức là chết chứ không phải chậm.

**2. `AttendanceDay` chia mảnh theo tháng trên `date`; `AttendanceRecord` thì không (§9.22.3b).**
Truy vấn một tháng chỉ chạm một mảnh, và dọn dữ liệu quá hạn là `DROP` một mảnh chứ không phải
`DELETE` vài triệu dòng. Bảng lượt chấm công giữ nguyên một bảng, đánh chỉ mục `(ts, id)` và
`(employeeId, ts, id)`; phân mảnh sớm là tự thêm việc vận hành mà chưa được gì.

**3. Danh sách dài đi bằng con trỏ, không bằng `OFFSET`.** `OFFSET 50000` bắt Postgres đếm qua
50 nghìn dòng rồi vứt đi, và cái giá đi thẳng theo độ sâu — đo trên **300.001 lượt quẹt**: trang
đầu **3,0 ms**, `OFFSET 49950` **18,8 ms**, `OFFSET 249950` **118,1 ms**.

Nhưng tiền không phải lý do chính. `OFFSET` **trả sai** khi có người ghi vào giữa hai trang: một
lượt quẹt mới rơi lên đầu danh sách thì mọi thứ dịch xuống một ô, và trang sau lặp lại đúng một
dòng trang trước đã hiện. Đo thật: chèn một lượt quẹt giữa trang 1 và trang 2 thì `OFFSET` lặp
**1 dòng**, con trỏ lặp **0**. Một bảng chấm công của công ty đang chạy thì **luôn** có người ghi
vào giữa hai trang — đó là điều kiện bình thường, không phải ngoại lệ.

Khoá con trỏ phải là **một cặp có thứ tự toàn phần**: `(ts, id)` cho lượt quẹt, `(code, id)` cho
nhân viên. Thiếu vế `id` thì hàng nghìn dòng cùng `ts` không có thứ tự xác định nào giữa chúng,
và mỗi lượt chạy có quyền xếp khác đi. Con trỏ là **chuỗi mờ** phía client: nó mã hoá cặp khoá
ấy, để không ai dựng con trỏ bằng tay rồi phụ thuộc vào hình dạng bên trong.

`OFFSET` không bị bỏ hẳn — phân trang nông vẫn rẻ và giao diện số trang cần nó — nhưng bị **chặn
trần** ở `MAX_OFFSET`. Quá trần thì từ chối kèm mã, và câu trả lời là dùng con trỏ. Một giới hạn
từ chối thẳng tốt hơn một truy vấn chậm dần mà không ai thấy nó chậm từ lúc nào.

**Hai cái bẫy khiến con trỏ chỉ trông giống con trỏ.** Thứ nhất, chỉ mục phải phủ **đúng cặp
khoá**: với chỉ mục chỉ trên `ts`, câu lệnh con trỏ vẫn quét ngược từ đầu rồi *lọc bỏ* — đo ở độ
sâu 50.000 thì `Rows Removed by Filter: 50001`, tức vẫn tuyến tính theo độ sâu, chỉ là mặc áo
con trỏ. Thứ hai, **phép so sánh phải thành chặn chỉ mục chứ không thành bộ lọc**: dạng
`(ts, id) < (x, y)` thì Postgres cho `Index Cond` (0,49 ms), còn dạng `ts < x OR (ts = x AND
id < y)` — thứ duy nhất ORM phát ra được — thì cho `Filter` (14,98 ms). Cách giữ cả hai: thêm
một vế `ts <= x` **trông thừa** bên cạnh, vì đó là vế duy nhất thành `Index Cond`; khi ấy phần
bị lọc chỉ còn bằng **số dòng trùng `ts`**, không còn theo độ sâu (0,99 ms). Vế thừa ấy không
được phép bị ai dọn đi vì tưởng nó lặp lại điều kiện phía sau.

Đo sau khi làm, 300.001 lượt quẹt, trang 50 dòng: con trỏ **2,23 → 2,19 → 1,47 → 1,36 ms** ở
trang 1, 100, 500, 1.000; `OFFSET` **1,08 → 2,24 → 4,98 → 7,26 ms**. Con trỏ đắt hơn ở trang
đầu và phẳng từ đó trở đi — đúng thứ cần: trang thứ 1.000 rẻ ngang trang đầu.

**4. Tìm theo chữ không phân biệt dấu, và đi bằng chỉ mục ba chữ.** Người ta gõ "nguyen" để tìm
"Nguyễn": bàn phím điện thoại thường không bật bộ gõ, và bộ gõ có bật cũng hay bị tắt cho nhanh.
So khớp vì vậy chạy trên chữ đã gập, `f_unaccent(lower(x))`: `f_unaccent` là vỏ `IMMUTABLE` bọc
`unaccent` của Postgres, vì bản gốc chỉ `STABLE` nên không vào được chỉ mục; bảng gập của nó đưa cả
`đ` về `d`. Từ khoá được chuẩn hoá NFC rồi mới gập, vì chữ gõ ở dạng tổ hợp (NFD) không khớp bảng
gập. `ILIKE '%nguyen%'` không dùng được B-tree, nên tên có chỉ mục GIN `gin_trgm_ops` trên
**chính biểu thức đã gập**, và truy vấn phải viết đúng biểu thức ấy thì chỉ mục mới được dùng. Mã
chỉ có chữ ASCII, nên chỉ mục ba chữ của nó nằm trên cột thô và so bằng `ILIKE`; thiếu nó thì vế
`OR` giữa tên và mã quét cả bảng. Ô tìm chung còn khớp lý do của đơn, nên lý do cũng có chỉ mục
ba chữ trên biểu thức đã gập. Dấu `%`, `_` trong từ khoá được thoát, để người gõ không vô tình
viết mẫu. Luật này áp cho **mọi** ô tìm theo chữ: ô tìm chung, danh bạ, ô chọn người, bảng công,
việc nhận và nghỉ việc, danh sách kiosk — một ô còn so có dấu là một chỗ người ta gõ "nguyen"
rồi tưởng không có ai. Prisma không biểu diễn được chỉ
mục trên biểu thức, nên lần sinh migration kế tiếp sẽ đòi xoá nó; §9.22.3c chặn lệnh ấy.

**5. Việc sống lâu hơn một request thì vào hàng đợi.** Chạy lương cho ba mươi nghìn người không
phải là một lượt HTTP. `PayrollRun` là một job BullMQ trên hàng `payroll`, worker tính theo lô
500 người, có `attempts` và `backoff`, và **idempotent theo `(runId, employeeId)`** để giao hai lần không đẻ hai phiếu.
Thử lại chỉ dành cho lỗi thoáng qua: lỗi nghiệp vụ mang mã 4xx, như thiếu chính sách, dừng job ngay
vì lần thử sau đọc cùng dữ liệu và ra cùng lỗi, chỉ giữ lượt ở `RUNNING` thêm mấy giây.

**6. Đếm chính xác chỉ khi cần chính xác.** `COUNT(*)` không dừng sớm được: nó quét hết mọi
dòng khớp điều kiện, kể cả khi người hỏi chỉ định nhìn năm mươi dòng đầu. Đo trên 300.001 lượt
quẹt: đếm đủ **11,63 ms**, đếm đủ có lọc **21,64 ms** — trong khi lấy chính trang ấy bằng con
trỏ chỉ mất **1,36 ms**. Sau khi luật 3 xong, **đếm trở thành phần đắt nhất của một trang**,
gấp khoảng tám lần phần lấy dữ liệu.

Cách chữa là **đếm có trần**: `COUNT(*)` trên một truy vấn con đã `LIMIT`, nên chi phí theo
**trần** chứ không theo số dòng của bảng. Đo: **2,20 ms** không lọc, **3,49 ms** có lọc. Đếm
tới trần thì trả về trần kèm dấu "chưa chính xác", và giao diện đọc nó thành "hơn 10.000".

**Trần đếm bằng đúng `MAX_OFFSET` của luật 3, và đó không phải trùng hợp.** Một tổng số lớn hơn
trần offset chỉ mô tả những trang mà chính luật 3 đã từ chối mở — đếm chính xác tới đó là trả
tiền cho một con số không ai bấm tới được. Hai hằng số này phải đi cùng nhau; tách ra là để lại
một bên đếm những trang bên kia không cho tới.

Danh sách nhỏ **không mất gì**: dưới trần thì con số vẫn chính xác như cũ, và một bộ lọc hẹp
kéo kết quả xuống dưới trần cũng thế. Chỉ danh sách thật sự dài mới thấy chữ "hơn".

Chỉ mục đi kèm: `Employee(departmentId, active)`, `Employee(managerId)`,
`AttendanceDay(employeeId, date)`, `AttendanceDay(date)`, `Request(employeeId, state)`, `Request(state, fromDate)`,
`LeaveRequest(state, from)`, `Payslip(runId)`, `Payslip(employeeId, periodId)`.

### 9.10 Cổng nhân viên và cổng quản lý

**Một ứng dụng, ba khuôn mặt, không phải ba ứng dụng.** Cùng một bản Next.js, và trang chủ đổi
theo vai. Dựng riêng một cổng nhân viên nghĩa là nuôi hai bản đăng nhập, hai bộ gọi API và hai
chỗ để quên vá.

| Vai | Trang chủ | Cột chính | Cột phụ |
|---|---|---|---|
| `EMPLOYEE` | Trang của tôi | **Hôm nay**: ca, các lượt chấm, đúng giờ hay muộn bao nhiêu phút. **Việc cần làm** — tài liệu phải ký, đơn bị trả lại — chỉ hiện khi có. **Bảy ngày tới**: ca của từng ngày kể từ hôm nay, ngày nghỉ, ngày lễ, ngày đã được duyệt nghỉ — ca ngày mai nằm ngay trong đó. **Đơn của tôi**: đang chờ và ba đơn vừa quyết, mỗi dòng mở đúng đơn ấy | **Phép còn lại** của năm. **Tháng này**: ngày làm, lần đi muộn, ngày thiếu lượt, mỗi số mở công của tháng ấy. **Phiếu lương gần nhất**: kỳ và số thực nhận, bấm là mở phiếu |
| `MANAGER` | Trang của tôi | như `EMPLOYEE`, và ngay sau *Hôm nay*: **Chờ tôi duyệt** — năm việc cũ nhất, quyết ngay tại chỗ, "xem tất cả N" — rồi **Nhóm hôm nay**: ai vắng, ai nghỉ phép, ai chưa chấm, mỗi nhóm một tab kèm số, mỗi tên mở hồ sơ | như `EMPLOYEE` |
| `HR` · `ADMIN` | Tổng quan | **Chờ tôi duyệt** như trên. **Việc của bàn nhân sự**: tab hợp đồng sắp hết · thử việc sắp hết · nhận việc quá hạn · ngày lệch giờ, mỗi tab sáu dòng và đường tới danh sách đầy đủ | **Hôm nay**: có mặt trên dự kiến kèm thước tỉ lệ, đi muộn, vắng không phép, nghỉ phép — mỗi số mở đúng danh sách của nó. `ADMIN` thêm **Kiosk**: đang chạy, mất kết nối, chờ duyệt, máy có bản mới |
| `PAYROLL` | Tổng quan | **Chờ tôi duyệt** như trên. **Kỳ đang mở**: năm bước chạy → soát → chốt → trả → gửi phiếu, bước đang ở, việc chặn chốt kèm số, nút vào kỳ | **Hôm nay** như trên |

**Hai trang chủ dùng hai cột của khung §9.12**: cột chính là việc, cột phụ 380 px là thứ để
liếc qua. Khối nội dung hẹp hơn 1024 px thì cột phụ xuống **sau** cột chính và các thẻ của nó
xếp hai thẻ một hàng, vì thứ người ta mở trang ra để làm luôn nằm trên cùng. Mọi thẻ cùng một dáng: dải đầu `LayerCard.Secondary` mang tên thẻ và đúng
một đường "xem tất cả" ở mép phải, thân `LayerCard.Primary` là các dòng. Không thẻ số liệu to,
không ô rỗng: một thẻ không còn gì thì nói một câu ngắn trong chính thân nó.

**Thẻ mà dữ liệu quyết định chiều cao thì về cùng một lúc.** *Việc cần làm* chỉ hiện khi có, *Đơn
của tôi* dài ngắn theo số đơn, hai thẻ của quản lý cũng vậy; dựng từng thẻ ngay khi query của nó về
là đẩy những thẻ đã vẽ phía dưới đi, và trang của nhân viên đo được CLS 0,502 trên Lighthouse mobile.
Nên *Hôm nay* dựng ngay, phần còn lại của cột chính là một khối xám không chữ tới khi mọi query quyết
định chiều cao của nó về, rồi cột phụ mới dựng. Khối xám không mang chữ nào, vì chữ đứng đó rồi dời
đi vẫn là một cú nhảy với người đang đọc dù không phần tử nào bị đo là xê dịch. Ở khổ hai cột, cột phụ
có khối xám của riêng nó, vì nó không nằm dưới thẻ nào.

**Mọi con số bấm được, và bấm là tới đúng danh sách có con số ấy.** Có mặt và đi muộn mở
`Chấm công` lọc đúng hôm nay; nghỉ phép mở sổ `Đơn từ` lọc đơn nghỉ đã duyệt phủ hôm nay. Vắng
không phép **mở danh sách tên ngay trên trang**, vì chưa trang tra cứu nào liệt kê người vắng
của hôm nay: `Bảng công` chỉ có ngày đã gộp, mà hôm nay chưa gộp (§9.8). Danh sách ấy mở bằng 20
người đầu theo mã, nói rõ còn bao nhiêu người, và *Tải thêm* đọc tiếp từng trang cho tới hết —
`/reports/team-today/:bucket`, cùng một định nghĩa với bản xem trước nên tổng và danh sách không
lệch. Tab *Lệch giờ* của bàn nhân sự làm y như vậy: thẻ giữ tối đa 200 dòng, *xem cả* mở toàn bộ
lượt đi muộn, chưa quẹt và mới quẹt vào của hôm nay theo từng trang.

**Hộp chờ duyệt thu nhỏ đọc cùng số đếm với thanh bên.** Đơn từ hiện năm dòng cũ nhất, quyết
được tại chỗ; mỗi hàng đợi khác đang có việc hiện một dòng kèm số, mở thẳng tab của nó. Số trên
đầu thẻ bằng tổng các dòng dưới nó — một thẻ ghi 6 mà thân báo không có gì là thẻ nói dối. Vì
tạm ứng chờ chi và khiếu nại lương là hàng đợi của hộp, chúng hiện ở đây chứ không lặp lại
trong thẻ của bàn lương.

Người dùng được đưa **thẳng** về trang chủ của vai mình, không qua một trang trung gian rồi mới
bị chuyển lần hai. Luồng sự kiện trực tiếp của kiosk ở trang `Kiosk`, nơi người ta đọc nó; trên
`Tổng quan` nó là một cột mã máy không ai hiểu.

**Hộp chờ duyệt là màn hình quan trọng nhất của `MANAGER`.** Nó phải trả lời một câu trong hai
giây: *còn gì đang đợi tôi* — và vẫn trả lời được khi hộp có năm nghìn việc. Nên:

- **Mỗi hàng đợi một tab kèm số** — đơn từ, khiếu nại lương, giấy xác nhận, đổi hồ sơ, người
  phụ thuộc, tạm ứng chờ duyệt, tạm ứng chờ chi, lượt chấm công chờ duyệt (§9.8) — số lấy từ tổng
  của server, đúng con số trên thanh bên. Tab đang mở nằm trên đường dẫn. Hàng đợi đang trống không
  hiện tab, trừ khi nó là tab đang mở: tám tab mà sáu tab ghi "0" thì tab có việc bị đẩy khuất khỏi
  màn 1280 px.
- **Mỗi tab tìm được theo mã và tên người xin, lọc theo loại, phòng ban (cả nhánh) và khoảng
  ngày**, mặc định cũ nhất lên trước vì việc chờ lâu nhất là việc trễ nhất.
- **Mỗi dòng đủ ngữ cảnh để quyết**: ai, mã, phòng ban, loại, ngày, mấy ngày, số dư sau khi
  duyệt — của cả hai năm khi đơn vắt năm (§9.5) — đã chờ bao lâu, và ai khác trong nhóm cũng nghỉ những ngày ấy. Số dư và số người trùng
  lịch server tính một lần cho cả trang, không phải mỗi dòng một lần gọi.
- **Duyệt được hàng loạt**: chọn nhiều dòng, duyệt một lần, hoặc từ chối một lần với một lý do
  chung. Mỗi dòng vẫn đi qua đúng các luật của một lần duyệt lẻ — không duyệt việc của chính mình,
  đơn đã được người khác quyết thì báo lại chứ không ghi đè.
- Bấm một dòng mở chi tiết với ô ghi chú; trên điện thoại hai nút quyết nằm ở đáy, ô lý do chỉ
  hiện khi từ chối.
- Hàng đợi của bàn nhân sự **không chứa việc của chính người đang xem**: việc ấy họ không quyết
  được, và để nó nằm đó là để số đếm không bao giờ về không.

### 9.11 Phiếu lương gửi đi bằng đường nào

**Mặc định gửi thông báo kèm đường dẫn, không đính kèm phiếu.** Một phiếu lương PDF trong hộp
thư là một phiếu lương nằm trong bản sao lưu của nhà cung cấp mail, trong máy chủ trung chuyển,
và trong mọi lần chuyển tiếp nhầm. Đường dẫn vào cổng nhân viên thì đòi đăng nhập và để lại
nhật ký ai đã xem: ai không phải chủ phiếu mở một phiếu thì để một dòng `payslip.read` dưới chính
người chủ (§9.24 luật 3), kèm id phiếu.

Vẫn có đường đính kèm cho nơi bắt buộc phải làm vậy, nhưng nó là **một lựa chọn phải bật**, và
khi bật thì PDF đặt mật khẩu. Không đặt nó làm mặc định.

Gửi đi qua hàng đợi riêng `payroll`, một job một người, **idempotent theo `payslipId`** —
hàng đợi giao ít nhất một lần, và không ai muốn nhận phiếu lương hai lần. Tính idempotent nằm
ở **cột `sentAt` của `Payslip`**, không nằm ở bộ nhớ của worker: worker khởi động lại thì bộ
nhớ mất, còn cột thì không. `sentAt` ghi đúng một lần, và thư đi chỉ đưa phiếu `ISSUED` sang `SENT`:
phiếu chủ đã mở giữ `VIEWED`, vì thư tới sau không làm người ta chưa đọc.

Tách khỏi `notify` vì hai việc có hậu quả khác nhau khi hỏng: một webhook thiết bị gửi trượt
là mất một dòng cảnh báo, một phiếu lương gửi trượt là một người không biết tháng này mình
được trả bao nhiêu. Chúng đáng có số lần thử lại và hàng chờ riêng.

**Thư gửi theo `Employee.locale`, và nội dung thư nằm ở đúng một chỗ.** Thư là bề mặt thứ tư
có chữ cho người đọc, ngoài ba bề mặt ở CLAUDE.md §3.1; nó không đi qua catalogue của kiosk hay
của dashboard, vì cả hai đều ở phía client còn thư thì sinh ở server. Nên nó có bảng chữ riêng
trong khối backend, hai ngôn ngữ, và **mặc định tiếng Việt** đúng như luật 4.

| Biến môi trường | Dùng làm gì | Thiếu thì sao |
|---|---|---|
| `MAIL_HOST`, `MAIL_PORT` | máy chủ SMTP | dev và test ghi log rồi bỏ qua; `production` **chết lúc boot** |
| `MAIL_USER`, `MAIL_PASSWORD` | đăng nhập SMTP | gửi không xác thực |
| `MAIL_FROM` | địa chỉ người gửi | dùng `MAIL_USER` |
| `APP_PUBLIC_URL` | gốc của đường dẫn trong thư | không sinh được link, coi như thiếu cấu hình |

**`MAIL_HOST` trống là hai chuyện khác nhau ở hai môi trường.** Lúc phát triển, bắt cắm SMTP mới
chạy được backend là một rào vô ích, nên thư đi vào log và mọi thứ khác vẫn sống. Trên máy có
địa chỉ công khai thì cùng cái nhánh ấy biến **một chốt an ninh thành một dòng log**: thư báo
"số tài khoản nhận lương của anh vừa bị đổi" là thứ duy nhất §9.17 mục 6 luật 3 dựa vào để một
lượt chiếm tài khoản không lặng lẽ chuyển lương đi nơi khác, và link đặt mật khẩu là đường duy
nhất một người mới vào được hệ thống. Cả hai hỏng **không phát ra tiếng nào** — không ngoại lệ,
không mã lỗi, người gửi thấy "đã gửi". Nên `NODE_ENV=production` mà thiếu `MAIL_HOST` thì
`validateEnv()` ném ngay, cùng chỗ với mọi biến bắt buộc khác: thà không lên được còn hơn lên
rồi nuốt thư.

**Đính kèm PDF chưa dựng.** §9.11 cho phép nó như một lựa chọn phải bật kèm mật khẩu; chừng nào
đường sinh PDF và đặt mật khẩu chưa có thì lựa chọn ấy **không tồn tại trong API**, chứ không
phải có mà không làm gì.

### 9.12 Giao diện: nhịp của một hệ quản trị nhân sự

Đây là phần mềm người ta mở tám tiếng một ngày, không phải trang giới thiệu. Nên nhịp của nó là
**dày mà đọc được**, không phải thoáng mà rỗng.

**Khung trang là khung của dashboard Cloudflare, dựng từ chính code của Kumo.** Chủ repo lấy
dashboard ấy làm mốc (25/09), và Kumo phát kèm hai *block* là chính trang tài nguyên của nó:
`PageHeader` và `ResourceListPage`. `components/ui/page.tsx` là hai block ấy chép về theo đúng
cách Kumo phát block, không phải một bố cục tự nghĩ. Từ trên xuống, mọi trang có năm tầng:

| Tầng | Chứa gì | Nguồn |
|---|---|---|
| Thanh bên | nhóm, mục, số đếm việc chờ, nút thu gọn thành dải icon | `Sidebar` |
| Thanh trên | vệt điều hướng sát lề trái; tìm kiếm, hộp chờ duyệt, chuông, menu tài khoản sát lề phải | mẫu *product header* trong tài liệu `Sidebar` |
| Thanh tab phụ | các trang anh em của một mục (§9.15), `Tabs` kiểu segmented | như `Security rules · DDoS protection` của Cloudflare |
| Đầu trang | tiêu đề 30 px, một câu mô tả, hành động chính bên phải; trang một bản ghi thêm viên trạng thái và tab nội dung | block `PageHeader` |
| Thân | cột chính và cột phải | block `ResourceListPage` |

**Nội dung là một khối rộng tối đa 1400 px, đặt giữa vùng còn lại.** Đúng số và đúng cách của
`ResourceListPage`: lề 24 px, lên 32 px từ `md` và 40 px từ `lg`. Màn nhỏ hơn khoảng 1700 px thì
khối lấp đầy và không có khoảng hở nào; màn rộng hơn thì hở **đều** hai bên, nên thu gọn hay mở
thanh bên thì khối vẫn cân. Thanh trên không bị bó theo khối: vệt sát lề trái, nút sát lề phải.

| Token | Dùng cho | Luật |
|---|---|---|
| `--width-shell` | trần bề rộng của khối nội dung, 1400 px | chỉ khung dùng; **không trang nào tự bó hẹp hơn** bằng `max-w-*` riêng |
| `--width-read` | một biểu mẫu hay một khối chữ nằm trong trang | không bao giờ bọc cả trang |

Luật "không trang nào tự bó" là lỗi 25/09 viết thành luật: 16 trang khi ấy bóp về 48 rem và căn
giữa, mỗi trang hẹp một kiểu, và cả app trông lệch.

**Cột phải chỉ có khi nó làm được một việc không chỗ nào khác làm.** Khi chính khối nội dung rộng
từ 1024 px trở lên, nó đứng bên phải, rộng 380 px, và **không bao giờ là một hộp cuộn riêng**: hai
thanh cuộn trên một trang là bắt người dùng đoán con lăn đang cuộn cột nào (hồ sơ một người, 26/09,
năm thẻ cao hơn màn). Vừa màn thì nó dính ngay dưới thanh trên; dài hơn màn thì nó cuộn cùng trang
tới khi đáy của nó chạm đáy màn rồi mới dính, nên thẻ cuối vẫn tới được bằng đúng thanh cuộn của trang.
Hẹp hơn thì nó xuống **sau** cột chính: thứ người ta vào trang để làm luôn nằm trên cùng. Khi cột chính mở đầu bằng một hàng công cụ — thanh lọc, bộ chọn tháng — cột phải bắt đầu ngang
thẻ đầu tiên dưới hàng ấy, không ngang hàng nút: đặt ngang hàng nút thì thẻ bên phải trông cao hơn
nội dung nó đi kèm. Mốc đo
trên khối chứ không đo bề ngang màn, vì thanh bên mở hay thu gọn đổi bề rộng khối tới 200 px: màn
1280 px với thanh bên mở chỉ còn khoảng 940 px, và đặt cột phải vào đó thì bảng còn 530 px. Nó chứa
đúng bốn loại thứ:

1. **Việc đang treo của chính danh sách ấy, dẫn thẳng tới chỗ xử lý** — người sắp hết thử việc,
   bước tiếp theo của một kỳ lương, người trong nhóm cũng nghỉ những ngày ấy.
2. **Tổng của cả tập đang lọc**, khi bảng chỉ hiện từng dòng — ngày công cả tháng, số lượt quẹt
   trong khoảng đang xem.
3. **Công cụ phụ của cả danh sách** — xuất theo bộ lọc đang áp, nhập, tải file mẫu, thao tác
   hàng loạt, danh mục con của trang như các mẫu checklist.
4. **Điều cần biết mà không biết thì làm sai** — một câu, gắn với đúng trang ấy.

Nó **không** chứa: bộ lọc, con số lặp lại thứ cột chính hay thanh công cụ đã hiện, lối tắt tới
trang mà thanh bên đã có, chữ đã nằm trong hộp thoại, và khối chữ chỉ để lấp chỗ. Trang không có
gì thuộc bốn loại trên thì **không có cột phải**, và bảng chiếm trọn bề ngang. Đó là trường hợp
thường, không phải ngoại lệ.

**Một bộ lọc có đúng một chỗ, và chỗ ấy là thanh công cụ trên bảng.** Lỗi 25/09 viết thành luật:
trang Tài sản có bộ lọc trạng thái trên thanh công cụ và cùng bộ lọc ấy dưới dạng danh sách số
đếm ở cột phải — hai điều khiển cho một việc, và cột phải chiếm 380 px để bảng bên trái phải cuộn
ngang. Số đếm theo từng giá trị đi vào **chính lựa chọn của bộ lọc** — "Đã cấp · 195" — nên người
dùng vẫn thấy phân bố mà chỉ nhìn một chỗ.

| Trang | Cột phải |
|---|---|
| Tổng quan · Trang của tôi | không có; bố cục theo §9.10 |
| Danh bạ | hợp đồng và thử việc sắp hết trong 30 ngày, vài tên đầu kèm số ngày, bấm mở hồ sơ, "xem tất cả" mở danh sách đầy đủ; công cụ: xuất Excel theo bộ lọc đang áp, nhập từ Excel, tải file mẫu, điều chỉnh lương hàng loạt. Việc làm trên những người đã chọn nằm trên thanh chọn của bảng, không ở cột phải (§9.20) |
| Thêm nhân viên | không có; câu "lưu xong hệ làm gì" nằm dưới tiêu đề |
| Hồ sơ một người | ca làm và nút xếp ca; đồng ý sinh trắc và nút ghi hoặc rút; kiosk đang gán và nút gán; tài khoản đăng nhập: trạng thái, mở tài khoản hoặc gửi lại liên kết; **nghỉ việc**, thẻ cuối cùng: một câu nói ngày cuối làm gì và nút cho nghỉ việc — trên điện thoại cột phải xuống sau cột chính, nên nó nằm cuối trang như mọi thao tác không đảo ngược được của một ứng dụng. Đã hẹn ngày thì thẻ ấy nhường cho băng trên đầu hồ sơ, có đổi ngày và huỷ. Đầu hồ sơ không có menu thao tác: một menu chỉ giấu đúng một việc là thêm một lần bấm, và trên điện thoại nó thành nút nổi đè lên ô nhập |
| Cây tổ chức | phòng ban đang chọn: mã, cấp trên, trưởng phòng, số người cả nhánh, trung tâm chi phí; sửa, chuyển nhánh, ngừng dùng; xem nhân viên của phòng; công cụ: tái cơ cấu. Trên điện thoại chọn một phòng mở tấm trượt |
| Nhận việc | các mẫu checklist: thêm, sửa, ngừng dùng |
| Chờ tôi duyệt · Sổ đơn từ | không có; hàng đợi là tab kèm số (§9.10) |
| Một đơn | người xin: mã, phòng ban, link hồ sơ; số dư phép, của cả hai năm khi đơn vắt năm; người trong nhóm cũng nghỉ những ngày ấy |
| Bảng công | tổng của tháng theo bộ lọc: ngày công, ngày vắng, ngày phép, giờ tăng ca, ngày đã sửa; nút tổng hợp lại tháng |
| Lượt chấm công | trong tháng đang xem: số người, tổng lượt, lượt lệch đồng hồ; xuất CSV |
| Công của tôi | tổng tháng: ngày làm, lần đi muộn, ngày thiếu lượt; nút xin sửa công |
| Kỳ lương | kỳ đang mở, bước nó đang ở và nút vào đúng bước ấy |
| Một kỳ lương | năm bước **chạy → soát → chốt → trả → gửi phiếu**: bước nào xong, bước nào đang tới, nút của đúng bước ấy; tổng kỳ: số phiếu, tổng thu nhập, thực nhận, chi phí của người sử dụng lao động |
| Chính sách lương | các phiên bản trước, bấm để xem |
| Kiosk | bản mới nhất từng loại kèm nút cập nhật cả đội; lịch sử bản phát hành; luồng sự kiện trực tiếp |
| Một kiosk | firmware, model, phiên bản danh sách, lần cuối thấy; đổi tên, đồng bộ lại, thu hồi |
| Lịch ca | số ngày làm, ngày lễ, ngày nghỉ của tháng; chú giải |
| Đơn từ của tôi | số dư phép; đơn đang chờ gửi vì mất mạng |
| Phiếu lương | các kỳ để chọn; quyết toán thuế cả năm |
| Cài đặt | mục lục các phần của trang |
| Tài sản · Tài liệu · Ca làm · Ngày lễ · Loại phép · Báo cáo · Tài khoản · Nhật ký · Chức danh · Pháp nhân · Phụ cấp · Lượt của một người · Giấy xác nhận · Sửa thông tin | không có |

**Hộp thoại là `LayerDialog`, và thao tác không hoàn tác được qua `LayerDialog.Alert`.** Biểu
mẫu tạo hay sửa mở trong `LayerDialog`: trên máy tính nó là hộp giữa màn, trên điện thoại nó tự
thành tấm trượt từ đáy. Ngoại lệ duy nhất là biểu mẫu dài hơn sức chứa của một hộp thoại — nhận
một người vào làm là khoảng hai mươi ô: nó có trang riêng, như *Create API token* hay *Invite
members* của Cloudflare, dựng theo khuôn ở đoạn kế. Hộp xác nhận **gọi tên thứ bị tác động và
nói hậu quả**, nút của nó là `destructive`, và trong lúc đang chạy thì không đóng được
(`dismissDisabled`). Kiểu bấm hai lần vào cùng một nút cho "chắc chưa" không còn dùng: nó không
nói hậu quả, và trên điện thoại lần chạm thứ hai rơi đúng chỗ lần thứ nhất.

**Biểu mẫu dài là một chồng hàng phần theo kiểu trang cài đặt của Cloudflare, không phải một cột
hẹp.** Mỗi phần là một `LayerCard` rộng hết khối nội dung: một phần ba bên trái mang tên phần và
đúng một câu nói phần ấy để làm gì và thiếu nó thì việc gì hỏng; hai phần ba bên phải là các ô
của phần ấy, lưới hai cột. Khi chính thẻ hẹp hơn 48 rem — trên điện thoại, hay ở cột chính cạnh
cột phải — tên và câu lên trên, các ô xuống dưới. Mọi phần mở sẵn: không gập, không viên đếm
"0/2", vì ô bị giấu là ô không ai điền. Nút nằm trên một thanh neo đáy cửa sổ suốt tới cuối
trang, sát phải: *Huỷ* là nút phụ, rồi tới *Lưu* là nút chính. Thanh ấy là `ui/bottom-bar.tsx`,
đặt ở chân cột nội dung chứ không trong biểu mẫu, nên rộng hết cột; trên máy tính nó cao đúng
bằng chân thanh bên (48 px) và cùng nền, để hai viền trên nối thành một đường. Cùng
biểu mẫu ấy làm tab *Thông tin* của hồ sơ thì giữ nguyên khuôn, chỉ bớt những ô chỉ đổi được qua
đơn.

**Bảng là `Table` của Kumo trong một `LayerCard`, và trên máy tính không bao giờ bắt người dùng
kéo ngang.** Hàng sọc; cả hàng mở bản ghi; cột số căn phải bằng chữ số đều bề ngang. Thao tác phụ
của một hàng nằm trong menu `⋯` cuối hàng, không phải một dãy nút. Không có cột *Sửa* và không có
nút chọn cột hiện: chủ repo chỉ ra 25/09 rằng nút ấy không có trang tử tế nào dùng. Để bảng vừa
khung:

- **Mỗi cột mang một mức ưu tiên từ 1 tới 3.** Cột mức 3 ẩn khi *chính khung bảng* hẹp hơn
  720 px, mức 2 ẩn dưới 560 px. Đo bằng container query trên khung bảng chứ không đo bề ngang
  màn, vì bề rộng của bảng đổi theo thanh bên và cột phải. Hai mốc ấy là sàn, không phải trần:
  bảng nào vẫn rộng hơn khung thì bỏ tiếp theo số đo thật — mức 3 trước, rồi mức 2 — và khung
  rộng lại đủ chỗ thì cột trở về, vì một bảng tám cột tràn cả ở khung 940 px. Thứ bị ẩn vẫn nằm
  trong bản ghi khi bấm vào hàng.
- **Tên và mã là một ô hai dòng**, không phải hai cột. Chữ dài cắt bằng dấu ba chấm và hiện đủ
  khi rê chuột.
- Trên điện thoại bảng thành thẻ, và thẻ hiện các cột mức 1.
- Bảng vẫn rộng hơn khung thì mép phải mờ dần, báo rằng còn nữa.

**Mọi danh sách phải qua phép thử năm nghìn dòng: giữa 5.000 dòng, người dùng tìm ra một dòng
trong hai thao tác.** Nghĩa là mỗi danh sách có ô tìm theo mã và tên của người liên quan, và bộ
lọc theo đúng những chiều người ta hỏi — trạng thái, loại, phòng ban, khoảng ngày. Danh sách không
qua phép thử là danh sách chưa xong, kể cả khi hôm nay nó mới có mười dòng. Danh sách dài dùng
*Tải thêm* kèm tổng số, không cắt im lặng, và mọi hàng đợi đều phân trang — không có danh sách
nào dừng ở 50 dòng mà không nói.

**Tìm, lọc và sắp chạy ở server, và nằm trên đường dẫn.** Bấm tiêu đề cột để sắp chỉ có khi
endpoint nhận `sort`; sắp trên những dòng đã tải là nói dối khi trang mới hiện 50 trên 5.000.
Trạng thái tìm, lọc và sắp ghi vào query string qua `lib/url-state.ts`, nên nút Back từ một bản
ghi trả người dùng về đúng danh sách họ đang lọc, và một đường dẫn gửi cho đồng nghiệp mở ra đúng
góc nhìn ấy.

**Bộ lọc là `Toolbar` của Kumo, áp ngay khi đổi.** Ô tìm chờ người gõ ngừng một nhịp rồi mới
hỏi; không có nút *Lọc* trừ khi truy vấn nặng. Lựa chọn của bộ lọc mang số đếm khi server trả
được số ấy rẻ. Trên điện thoại bộ lọc thu vào một nút mở tấm trượt (§9.21.1).

`Toolbar` là một dải liền không xuống dòng, nên thanh lọc **không bao giờ tràn khỏi khung của nó**:
tràn là nó chui xuống dưới cột phải hay đè lên nút bên cạnh, và bấm vào bộ lọc thành bấm vào thứ
nằm trên. Thanh tự chọn dạng rộng nhất còn vừa: một dải chứa ô tìm và mọi bộ lọc; không vừa thì ô
tìm một hàng, các bộ lọc một dải ở hàng dưới; vẫn không vừa thì ô tìm và nút *Bộ lọc* mở tấm trượt
như trên điện thoại. Nút một bộ lọc rộng tối đa 240 px, giá trị dài cắt bằng dấu ba chấm; danh
sách nó mở được rộng hơn nút, còn danh sách của một ô trong biểu mẫu thì rộng đúng bằng ô (§4.7).

**Biểu mẫu nói rõ ô nào bắt buộc, và nói vì sao.** Theo quy ước của Kumo: ô bắt buộc không gắn
dấu, ô không bắt buộc hiện "(không bắt buộc)" — qua `ui/optional.tsx`, vì `required={false}` của
Kumo in cứng chữ tiếng Anh. Ô mà thiếu thì một việc phía
sau hỏng mang một dòng mô tả nói đúng hậu quả ấy — email cá nhân thiếu thì không gửi được tài
khoản và phiếu lương, và câu ấy nằm ngay dưới ô email, không trong một banner cuối biểu mẫu. Độ
dài tối đa trên biểu mẫu bằng đúng giới hạn của DTO, để người dùng không chỉ biết mình gõ quá dài
sau khi đã bấm lưu. Lỗi từ server là một `Banner` ngay trên nút chính — trong hộp thoại, hay trên
thanh nút của biểu mẫu dài; lỗi gắn được với một ô thì hiện dưới ô ấy. Nút chính không bao giờ bị
khoá mà không nói vì sao. Ngày chọn bằng `ui/date-field.tsx`: lịch của Kumo trong một popover
trên máy tính, bánh xe của hệ điều hành trên điện thoại. Danh sách chọn dài — phòng ban, chức
danh, người — là `Combobox` tìm được, không phải `Select`. **Ô chọn nào mở ra cũng có thứ để
chọn:** ô chọn người mở ra là hai mươi người đang làm, người của phòng ban mà biểu mẫu đã biết
đứng trước, gõ thì tìm theo mã hay tên; danh mục còn rỗng thì danh sách nói phải làm gì và ở đâu,
không phải một hộp trống.

**Đăng xuất nằm trong menu tài khoản ở góc phải thanh trên, và trong *Cài đặt*.** Cả hai chỗ
đều cần hai lần bấm có chủ đích. Thứ bị cấm là một nút đăng xuất thường trực dưới thanh bên,
cạnh những mục người ta bấm cả ngày: tần suất dùng vài lần một ngày, còn hậu quả bấm nhầm là
mất hết việc đang làm dở. Menu tài khoản hiện email đang đăng nhập và vai.

**Đăng xuất là của cả trình duyệt, và không chờ mạng.** Người dùng tiếp theo của cùng một trình
duyệt không được thấy một dòng nào của người trước, nên đăng xuất xoá mọi thứ của tài khoản trên
máy: bộ nhớ đệm dữ liệu, ngăn đọc của service worker, bản nháp cất theo tài khoản, vé của bước mã
đang dở. Trình duyệt ghi dấu "đã đăng xuất có chủ đích" vào cookie `signed=out` trên chính domain
của app — chung cho mọi tab, và proxy đọc được — còn đăng nhập ghi `signed=in`. Còn dấu `out` thì
không trang nào được đổi cookie refresh lấy phiên mới, cho tới lần đăng nhập bằng mật khẩu kế
tiếp. Vì thế bấm đăng xuất lúc mất mạng vẫn đăng xuất ngay: máy chủ không nghe
thấy thì phiên ấy hết theo đồng hồ của nó, còn trình duyệt không bao giờ dùng lại cookie ấy. Tab
khác đang mở bị cắt ở lần đọc kế tiếp, vì đăng xuất cắt luôn vé access của phiên (§9.23). Một tab
nhận về vé của người khác — đăng xuất rồi đăng nhập người khác ở tab bên — thì bỏ mọi thứ đã đọc
của người trước, kể cả ổ cắm realtime, trước khi vẽ.

**Nút lùi và tiến không mở ra trang mà trình duyệt không được xem, và thanh địa chỉ không nhảy.**
Như Facebook: đăng xuất xong, bấm lùi từ form không trỏ về địa chỉ nào trong app. Lúc đăng xuất,
trang gấp mọi mục lịch sử của app trong tab về đúng một mục là form, bằng Navigation API nơi
trình duyệt có, nên lùi một lần là rời trang như ở mọi trang web khác. Nơi chưa gấp được — trình
duyệt chưa có Navigation API, hay tab bị cắt phiên từ tab khác — mỗi lần lùi hay tiến trúng một
trang app thì mục ấy được ghi lại thành trang đang hiện trước khi router kịp vẽ, nên màn hình và
thanh địa chỉ đứng yên. Đăng nhập xong thì form được đối xử y như vậy: lùi hay tiến trúng form thì
trang đang hiện đứng yên, và đăng nhập thay chỗ của form trong lịch sử. Trang tải từ server theo
đúng luật ấy ngay ở proxy, trước khi vẽ một điểm ảnh: trình duyệt mang dấu `out` xin một trang
ngoài nhóm đăng nhập thì nhận thẳng form, mang dấu `in` xin form thì về trang chủ máy ấy mở lần
trước. Dấu chỉ quyết định vẽ gì, quyền vẫn do api; lượt gia hạn hỏng vì bất cứ lý do gì cũng xoá
dấu `in`, để proxy không đẩy qua đẩy lại giữa form và trang chủ. Đổi ngôn ngữ theo cùng luật:
lùi hay tiến sau khi đổi mở trang cũ bằng thứ tiếng vừa chọn (§4.7). Trang do bộ nhớ đệm lùi-tiến
(bfcache) trả về thì tải lại, vì nó mang theo bộ nhớ lúc rời đi, cả vé access lẫn dữ liệu đã đọc.
Trang mà vai không được mở thì không dựng lên, và không gửi lần đọc nào, trong lúc nó được đưa
về trang chủ.

**Thanh bên thu gọn thành dải icon, và rê chuột tới là nó mở ra đè lên nội dung** — chế độ
`peekable` của `Sidebar` Kumo, không xô trang. Mở và đóng đi qua một nhịp chủ ý như Cloudflare: chuột
phải dừng trên dải chừng 150 ms mới mở, rời ra chừng 300 ms mới đóng. Kumo mở và đóng ngay tức
khắc, nên chỉ lướt chuột qua mép trái hay đi xuống nút thu gọn là thanh bên bật ra rồi sập lại. Lựa chọn thu gọn được nhớ trong cookie để server vẽ
đúng ngay lần tải sau, không nháy. Dấu và tên ở đầu thanh bên là liên kết về trang chủ của vai,
điều hướng phía client.

**Bốn cửa đăng nhập là một cột yên tĩnh, không phải một thẻ giữa màn** — tinh thần của màn đăng
nhập Claude, dựng bằng token và component của Kumo. Ba tầng: dấu và tên ở trên; ở giữa một cột
400 px đặt cao hơn tâm màn một chút; chân trang có đổi ngôn ngữ và sáng tối. Cột mang một tiêu đề
30 px, một câu, các ô cỡ lớn không bọc viền thẻ, "Quên mật khẩu?" ngay trên hàng nhãn của ô mật
khẩu, một nút chính rộng hết cột, và một dòng nhắc rằng tài khoản do bộ phận nhân sự mở qua thư
mời. Không ảnh minh hoạ, không nhãn hiệu nào ngoài dấu của hệ.

**Năm luật hình thức**

1. **Dẫn bằng việc, không dẫn bằng số.** Trang chủ của người duyệt mở ra danh sách việc đang
   đợi, không mở ra bốn thẻ số liệu to. Thẻ số liệu to chỉ đúng khi con số ấy là thứ người ta
   vào để xem, và với HR thì hiếm khi vậy.
2. **Trạng thái mang hình dạng, không chỉ mang màu.** Đang chờ, đã duyệt, từ chối, quá hạn —
   mỗi thứ một viên nhãn có chữ. Màu là lớp thứ hai, vì một phần trăm nam giới không phân biệt
   được đỏ với lục. **Bốn tông ấy — chờ, tốt, xấu, trung tính — khai đúng một chỗ**, ở
   `components/ui/pill.tsx`. Mỗi phân hệ tự vẽ lấy viên nhãn của mình thì một trạng thái giống
   nhau trông khác nhau tuỳ trang, và khi ấy màu không còn nói được gì.
3. **Bảng là công cụ, không phải bản in.** Cột số căn phải và dùng chữ số đều bề ngang; hàng
   giữ nguyên chiều cao; bảng co bằng cách bớt cột ít quan trọng, không bằng cách bắt cuộn ngang.
4. **Tiền và giờ không bao giờ hiện trần.** Một con số lương luôn đi kèm đơn vị và kỳ; một con
   số giờ luôn nói rõ là giờ làm hay giờ tăng ca.
5. **Mọi thao tác nói kết quả.** Thành công hay lỗi đều ra toast; lỗi của một trường còn hiện
   ngay dưới trường ấy; thao tác không hoàn tác được phải qua `LayerDialog.Alert`. Một nút bấm
   xong mà trang không đổi gì thì người dùng bấm lại, và lần thứ hai ấy là lần gây hại. Lưu
   xong thì người dùng **ở lại chỗ vừa sửa**, không bị đưa về danh sách.

**Bảng màu là token của Kumo** (§4.7): xám trung tính, xanh chính `#056DFF`, và bốn màu trạng
thái. Khung — thanh bên, thanh trên, thanh tab phụ, nền trang — cùng một màu `kumo-canvas`; thẻ,
bảng và hộp thoại là `kumo-base`. Như dashboard Cloudflare: khung lùi lại, nội dung nổi lên. Vai
trò của màu nhấn không đổi: nó dành cho hành động chính, không rải khắp nơi.

**Dấu của hệ nói đúng việc hệ làm: một gương mặt trong khung quét.** Bốn góc khung quét, hai mắt
và một nụ cười, nét trắng trên nền mực gần đen; nụ cười màu xanh lá của "đã chấm công". Nó là
biểu tượng ứng dụng trên màn hình chính, favicon, dấu ở đầu thanh bên và ở các cửa đăng nhập.
Nền mực đứng được trên cả màn hình chính sáng lẫn tối, điều mà một ô xanh dương bão hoà hay một ô
trắng không làm được, và nó tách dấu của hệ khỏi màu xanh của nút bấm. Bản `maskable` giữ hình
trong vùng an toàn 80 % để launcher cắt tròn không mất góc; biểu tượng nhỏ trên thanh thông báo
là bản một màu.

**Màn hình tối thiểu để chạy được**: danh bạ nhân viên, hồ sơ một người, cây tổ chức, đơn nghỉ
phép, hộp chờ duyệt, bảng công tháng, phiếu lương của tôi, chạy kỳ lương, cấu hình chính sách.
Chín màn ấy là ranh giới giữa "chạy được" và "trình diễn được".

### 9.13 Bản đồ phân hệ đầy đủ

Mười sáu phân hệ. Cột *giai đoạn* không phải để hoãn việc — nó nói **cái gì chặn cái gì**: một
phân hệ chỉ vào được giai đoạn sau khi thứ nó đứng trên đã có thật.

| # | Phân hệ | Giữ gì | GĐ |
|---|---|---|---|
| 1 | **Hồ sơ và tổ chức** | nhân viên, phòng ban (cây), chức danh, hợp đồng, người phụ thuộc | 1 |
| 2 | **Quyền và phạm vi** | vai, phạm vi dòng, nhật ký thay đổi | 1 |
| 3 | **Chấm công** | lượt quẹt, ngày công, ca, ngày lễ, sửa tay có vết | 1 |
| 4 | **Nghỉ phép** | loại phép, số dư, đơn, luồng duyệt | 1 |
| 5 | **Lương** | mức lương theo thời hạn, kỳ, lượt chạy, phiếu, dòng phiếu | 2 |
| 6 | **Chính sách pháp lý** | giảm trừ, tỷ lệ bảo hiểm, biểu thuế — đều có ngày hiệu lực | 2 |
| 7 | **Cổng nhân viên** | hồ sơ của tôi, công của tôi, phép của tôi, phiếu lương của tôi | 2 |
| 8 | **Cổng quản lý** | hộp chờ duyệt, nhóm của tôi, lịch nghỉ nhóm | 2 |
| 9 | **Tài liệu và chính sách nội bộ** | văn bản có phiên bản, xác nhận đã đọc | 3 |
| 10 | **Onboarding / offboarding** | danh sách việc theo mẫu, bàn giao, thu hồi quyền | 3 |
| 11 | **Tài sản cấp phát** | máy móc, thẻ, đồng phục — cấp, thu, mất | 3 |
| 12 | **Đánh giá và mục tiêu** | chu kỳ đánh giá, mục tiêu OKR/KPI, phản hồi | ngoài phạm vi |
| 13 | **Đào tạo** | khoá, ghi danh, kết quả, chứng chỉ có hạn | ngoài phạm vi |
| 14 | **Tuyển dụng** | tin tuyển, ứng viên, vòng phỏng vấn, thư mời | ngoài phạm vi |
| 15 | **Khảo sát và ghi nhận** | khảo sát nhanh, ghi nhận đóng góp, thông báo nội bộ | ngoài phạm vi |
| 16 | **Phân tích nhân sự** | biến động, nghỉ việc, chi phí lương, chuyên cần | ngoài phạm vi |

**Giai đoạn 1 là thứ không có thì không có gì khác chạy được.** Không có cây tổ chức thì không
có người duyệt; không có ngày công thì không có lương. Giai đoạn 2 biến nó thành thứ nhân viên
mở ra hằng ngày. Giai đoạn 3 là bề rộng. **Phân hệ 12–16 nằm ngoài phạm vi bản này** (chủ repo
chốt 18/10): hệ dừng ở mười một phân hệ, còn quyết định của năm phân hệ kia ở §9.16 giữ lại cho
lần làm tiếp.

**Một luật chung cho cả mười sáu**: phân hệ nào cũng gắn vào `employeeId` và **không phân hệ
nào sở hữu bản sao hồ sơ nhân viên**. Chép tên và phòng ban sang bảng tuyển dụng hay bảng đánh
giá là tạo ra hai sự thật, và cái sai sẽ luôn là cái không ai nhớ tới (cùng nguyên tắc §4.9).

### 9.14 Vòng đời nhân viên là xương sống nối các phân hệ

Các phân hệ không đứng cạnh nhau, chúng nối vào một trục:

```
ứng viên ──► nhận việc ──► đang làm ──────────────► nghỉ việc
   │            │             │                        │
 tuyển       onboarding    chấm công                offboarding
 dụng        tài sản       nghỉ phép                thu hồi quyền
 (14)        tài liệu      lương                    thu tài sản
             (10, 11, 9)   đánh giá, đào tạo        lương chốt cuối
                           (3,4,5,12,13)            (10, 11, 5)
```

**Chuyển trạng thái là sự kiện, không phải một ô để sửa.** Viết mỗi việc kèm theo thành một chỗ
bấm riêng là bảo đảm có ngày ai đó quên một bước. Hai đầu của trục vì vậy là hai đường ghi,
`POST /employees/:id/onboard` và `POST /employees/:id/offboard`, đối xứng nhau về hình dạng.

**Nhận việc ghi năm thứ trong một lượt**: hợp đồng, mức lương đầu tiên, số dư phép, danh sách
việc onboarding, và tài khoản đăng nhập. Ba điều làm nên hình dạng ấy:

- **Hợp đồng sinh ra ở `DRAFT`.** Chính danh sách việc onboarding mang việc *ký hợp đồng lao
  động*, và một hợp đồng chỉ đóng dấu `signedAt` lúc chuyển sang `ACTIVE`. Sinh thẳng `ACTIVE`
  là biến việc ấy thành lời nói dối ngay hôm đầu.
- **Mức lương là một dòng `CompensationRecord` lý do `HIRE`**, không phải một ô trên hồ sơ —
  §9.6 đòi lương có thời hạn, và mốc đầu tiên là ngày vào làm. Thiếu nó thì phiếu lương đầu
  tiên tính trên không, và §9.18 mục 4 đã đếm sẵn *người chưa có mức lương hiệu lực* là việc
  phải đóng trước khi chốt kỳ. Nhận việc chỉ ghi **mức đầu tiên**: người đã có bất kỳ dòng lương
  nào thì phần lương được bỏ qua (`PAY_EXISTS`), dù ngày vào làm gửi lên là ngày nào, vì mọi mức
  sau mức đầu là một lần tăng lương và đi đường tăng lương. Dòng ấy ghi qua cùng cửa với
  `/compensation` (§9.6) và chịu đúng luật của cửa ấy.
- **Phép chia theo phần còn lại của năm**: `daysPerYear × số ngày còn lại ÷ số ngày trong năm`,
  làm tròn về bội 0,5 vì nửa ngày là đơn vị nghỉ nhỏ nhất. Vào ngày 01/10 của một năm 365 ngày,
  một loại phép 12 ngày cho `3,0`.

**Lượt nhận việc chạy lại được, và chạy lại không nhân đôi thứ gì.** Phần nào đã có thì bỏ qua,
và điều đó **ràng buộc ở tầng dữ liệu** chứ không phải kiểm trong code: `ChecklistRun` là duy
nhất theo `(employeeId, kind)`, `LeaveBalance` duy nhất theo `(employeeId, leaveTypeId, year)`.
Nhờ vậy một lượt đứt giữa chừng sửa được bằng đúng cái nút đã bấm, và người đã nằm sẵn trong
hệ từ trước cũng vá được bằng cùng một đường.

**Không phần nào trong năm thứ ấy làm hỏng cả lượt.** Không có mẫu danh sách việc nào khớp,
người ấy chưa có địa chỉ thư riêng, hay phần ấy vốn đã có từ lượt trước — cả ba đều là chuyện
của cấu hình và của lần chạy trước, không phải của lượt tuyển này; đường ghi trả về **những gì
nó đã làm và những gì nó đã bỏ qua, kèm lý do**, y như nghỉ việc trả về thứ còn treo. Chỉ ba
điều là lỗi, và cả ba nói về con người chứ không về năm thứ kia: không có hồ sơ ấy, hồ sơ ấy đã
nghỉ việc, và hồ sơ ấy là của chính người bấm (`SELF_DECISION`) — nhận việc cho chính mình là
tự viết hợp đồng và tự đặt lương mình (§9.4).

**Thư mời xếp hàng sau khi giao dịch đã commit**, không nằm trong nó: đẩy job trong một giao
dịch là gửi thư cho một lượt có thể rollback. Cái giá là một khe hở giữa commit và lúc xếp
hàng, và §9.4 đã có sẵn đường vá — phát lại liên kết.

**`POST /employees` vẫn là đường ghi một dòng, và nó không được mọc thêm hợp đồng.** Nhập file
không gọi nó từng dòng: ba mươi nghìn request là ba mươi nghìn giao dịch, và một dòng hỏng ở giữa
để lại nửa công ty. Nhập ghi theo khối trong **một** giao dịch, qua cùng các phép kiểm của đường
một dòng, và ghi **một dòng audit cho mỗi người** được tạo hay được sửa (§9.24). Nhận việc là một việc làm **lên** một hồ sơ đã có, đúng như nghỉ
việc.

**Nghỉ việc có hai mốc: ghi nhận và đóng hồ sơ.** `POST /employees/:id/offboard` ghi ngày làm
việc cuối vào `leaveDate`; đó là một ngày nghiệp vụ theo `APP_TIMEZONE` (§9.8), và người ấy
**làm trọn ngày đó**. Ngày cuối là hôm nay hoặc đã qua thì hồ sơ đóng ngay trong lượt bấm. Ngày
cuối còn ở phía trước thì lượt bấm chỉ **hẹn**: hồ sơ vẫn `active`, đăng nhập vẫn dùng được,
kiosk vẫn giữ mặt, người ấy vẫn nằm trong danh sách phải có mặt hằng ngày. Những gì đọc
`leaveDate` thì mở ra ngay từ lúc hẹn: danh sách kiểm của kỳ lương, phiếu chốt cuối (§9.18 mục
8), và báo cáo thứ còn treo — tài sản chưa thu, đơn chưa quyết, tạm ứng chưa trừ. Khoá tài khoản
ngay lúc HR bấm là lấy đi của người ta những ngày họ còn đi làm: không vào được hệ thống, rơi
khỏi danh sách phải có mặt, trong khi vẫn quẹt mặt ở cửa mỗi sáng.

**Đóng hồ sơ là đúng một hàm**, dùng chung cho lượt bấm và cho job `leavings-due` trên hàng đợi
`people`, chạy 00:05 mỗi ngày theo `APP_TIMEZONE`. Job đóng mọi hồ sơ còn `active` có ngày cuối
**trước hôm nay**, tức đầu ngày hôm sau ngày cuối; một lần chạy bị lỡ thì lần sau đóng bù. Hàm
ấy tắt `active` của hồ sơ và của tài khoản, đóng mọi phiên và cắt vé đang cầm (§9.23), tính lại
vai `MANAGER` của người quản lý (§9.4), quên phạm vi nhìn thấy đã lưu, xoá mẫu khuôn mặt ở
server và mọi kiosk từng nhận nếu người ấy có (§9.19), và ghi một dòng `employee.deactivate` —
người bấm đứng tên khi đóng ngay, dòng của job không có người đứng tên. Bước ghi đầu tiên là một
câu có điều kiện `active = true AND leaveDate <= ngày ấy`, nên hai lượt chạy chồng nhau hay chạy
lại chỉ đóng một lần, và một lịch vừa bị huỷ không bị đóng nhầm.

**Hồ sơ mà một tài khoản `ADMIN` gắn vào là việc của `ADMIN`.** Ghi nhận, đổi hay huỷ lịch nghỉ
của hồ sơ ấy chỉ `ADMIN` làm được (`LEAVING_ADMIN_ONLY`): đóng hồ sơ là khoá tài khoản, và bàn
nhân sự không được khoá người quản trị hệ thống. Hàm đóng hồ sơ đếm quản trị như §9.4, trong chính
giao dịch của nó, và từ chối (`LAST_ADMIN`) khi đóng là hết `ADMIN` đang dùng. Lượt bấm có ngày
cuối đã tới thì được hỏi luật ấy trước khi ghi ngày nào, nên bị từ chối là không để lại lịch; job
đêm gặp hồ sơ ấy thì bỏ qua, ghi log, và đêm sau thử lại — nó không bao giờ khoá quản trị viên
cuối cùng.

**Cho nghỉ nhiều người một lúc là đúng lượt lẻ ấy, làm cho cả lô** (§9.20). Cả lô chung một ngày
làm việc cuối và một lý do. Người đã nghỉ, người đã có lịch nghỉ, **chính người bấm**, và người cầm
tài khoản `ADMIN` vào danh sách bỏ qua kèm mã: chọn cả phòng Nhân sự mà khoá luôn tài khoản đang
bấm là mất người cầm việc giữa chừng, và một quản trị viên chỉ nghỉ qua lượt lẻ, nơi hai luật ở
đoạn trên trả lời ngay. Ngày cuối ghi cho cả lô trong một giao dịch, có điều kiện như lượt lẻ, mỗi
người một dòng `employee.offboard`. Ngày ấy đã tới thì các hồ sơ đóng qua job `leavings-now` trên
hàng đợi `people`, từng người bằng đúng hàm đóng hồ sơ ở trên và người bấm đứng tên; vì câu ghi có
điều kiện, job giao lại hay chạy chồng với `leavings-due` cũng chỉ đóng mỗi hồ sơ một lần.

**Lịch nghỉ đổi được và huỷ được cho tới lúc hồ sơ đóng.** `PATCH /employees/:id/offboard` đổi
ngày cuối; ngày mới đã tới thì hồ sơ đóng ngay như ở lượt ghi nhận. `DELETE` cùng đường huỷ
lịch: `leaveDate` về rỗng và người ấy làm tiếp như chưa từng có lịch. Hồ sơ đã đóng thì không đổi,
không huỷ được (`LEAVING_CLOSED`): mặt đã xoá, phiên đã chết, và một nút huỷ lúc ấy hứa trả lại
thứ không trả lại được. Ghi nhận lần hai khi đã có lịch bị từ chối (`LEAVING_SCHEDULED`) để
không ai vô tình ghi đè ngày của người khác. Không ai đổi hay huỷ lịch nghỉ của chính mình
(`SELF_DECISION`, §9.4): người nhân sự bị cho nghỉ mà tự lùi ngày cuối của mình là tự giữ mình
lại trên bảng lương.

**Một người nghỉ việc không bao giờ bị xoá.** Bảng lương năm ngoái phải tra ra được họ. Khi hồ
sơ đóng, cờ `active` tắt, tài khoản khoá, dữ liệu sinh trắc **xoá** (§7.5 — mẫu khuôn mặt là thứ
duy nhất bị xoá thật), hồ sơ ở lại.

### 9.15 Kiến trúc thông tin: ba loại màn hình, không phải một danh sách dài

Phần mềm HR chết vì thanh bên hai mươi mục ngang hàng nhau. Chữa bằng cách phân loại **theo
việc người ta đang làm**, không theo tên phân hệ:

| Loại | Trả lời câu hỏi | Ví dụ |
|---|---|---|
| **Việc** | *tôi phải làm gì bây giờ* | hộp chờ duyệt, danh sách onboarding, kỳ lương đang mở |
| **Tra cứu** | *tình hình thế nào* | danh bạ, bảng công, lịch nghỉ, cây tổ chức |
| **Cấu hình** | *hệ thống chạy theo luật nào* | loại phép, ca, chính sách thuế, mẫu onboarding |
| **Báo cáo** | *xu hướng ra sao* | biến động nhân sự, chi phí lương, chuyên cần |

**Bốn loại này ở bốn nơi khác nhau trên màn hình.** Việc nằm ở trang chủ và mang số đếm trên
thanh bên. Tra cứu nằm ở thanh bên chính. Cấu hình nằm sau một mục *Thiết lập* riêng, vì người
ta mở nó vài lần một quý. Báo cáo nằm riêng vì nó là chỗ người ta ngồi lâu.

**Thanh bên chia nhóm và gập được, có số đếm.** Số đếm trên *Chờ duyệt* là thứ cho phép một
trưởng phòng biết có việc mà **không phải mở trang** — và nó là lý do người ta quay lại mỗi
ngày. Không có nó thì mọi thứ đều phải nhớ.

```
Hôm nay        ▸ Tổng quan
Tôi            ▸ Trang của tôi · Công của tôi · Lịch ca · Yêu cầu của tôi · Phiếu lương · Tài liệu của tôi
Chờ duyệt (3)  ▸ Hộp chờ duyệt
Nhân sự        ▸ Nhân viên · Nhận việc · Tài sản · Tài liệu
Thời gian      ▸ Chấm công · Ca & lịch nghỉ · Báo cáo
Lương          ▸ Lương
Vận hành       ▸ Kiosk
Thiết lập      ▸ Danh mục · Hệ thống · Thông báo · Cài đặt
```

**Một mục thanh bên mở ra được nhiều trang anh em, và chúng nối nhau bằng thanh tab phụ** (§9.12).
Hai trang cùng trả lời một loại câu hỏi về cùng một thứ thì là hai góc nhìn của một mục, không
phải hai mục ngang hàng — đặt chúng thành hai dòng trên thanh bên là đúng cái bệnh hai mươi mục
mà mục này chữa. Như Cloudflare để `Security rules` và `DDoS protection` thành hai tab dưới một
mục `Security`:

| Mục trên thanh bên | Tab phụ |
|---|---|
| Nhân viên | Danh bạ · Cây tổ chức |
| Chấm công | Bảng công · Lượt chấm công |
| Hộp chờ duyệt | Chờ tôi duyệt · Sổ đơn từ |
| Ca & lịch nghỉ | Ca làm · Ngày lễ · Loại phép |
| Lương | Kỳ lương · Chính sách lương |
| Hệ thống | Tài khoản · Nhật ký |
| Danh mục | Chức danh · Pháp nhân · Phụ cấp |
| Yêu cầu của tôi | Đơn từ · Giấy xác nhận · Sửa thông tin |

Bốn luật đi kèm, đều đọc từ `lib/nav.ts`:

1. **Tab lọc theo vai như mục.** Vai không mở được trang nào thì không thấy tab ấy; mục còn một
   tab thì không vẽ thanh tab phụ.
2. **Mục trỏ tới tab đầu tiên vai ấy mở được**, và sáng lên khi đứng ở bất kỳ tab nào của nó.
3. **Một trang ở trên thanh bên hoặc trong thanh tab phụ, không ở cả hai.** Một đích tới hiện
   hai chỗ làm menu trông dài mà không nói thêm gì.
4. **Hộp và sổ vẫn là hai thứ** (luật ngay dưới): hai tab, hai mặc định. Chung một mục chỉ là
   chung một chỗ để tìm.

**Nhóm nào rỗng với vai của người đang xem thì không hiện.** Một nhân viên thường thấy đúng hai
nhóm: *Tôi* và *Thiết lập*. Làm mờ đi thay vì ẩn là cố ý khoe những gì họ không được đụng.

**Mỗi phân hệ có đúng một màn hình "về một người".** Hồ sơ nhân viên là trang có tab: thông tin,
hợp đồng, chấm công, nghỉ phép, lương, tài sản, nhận việc, hồ sơ giấy. Không rải mỗi thứ một
trang rồi bắt HR tìm lại người đó bảy lần.

**Tab đọc được thì phải ghi được ngay trên tab ấy.** Một tab hợp đồng chỉ liệt kê hợp đồng, một
tab lương chỉ liệt kê mốc lương, một tab tài sản chỉ liệt kê thứ đang cầm — cả ba đều là ngõ cụt
theo đúng luật 1, và cả ba đều có đường ghi ở backend từ lâu: `POST /contracts`,
`POST /compensation`, `POST /assets/:id/hand-over`. Chỗ ghi đứng cạnh chỗ đọc thì người dùng
không phải nhớ trang thứ hai, và người viết code không quên rằng hai nửa ấy là một việc.

**Ca làm của một người đứng ở cột phải hồ sơ, cùng chỗ với kiosk và tài khoản.** HR thấy người ấy
đang áp dụng ca nào, ca nào sắp tới, xếp ca từ một ngày và bỏ một phân công ngay tại đó, qua
`GET /shifts/people/:employeeId` và hai đường ghi sẵn có của `Ca làm`. Trang `Ca làm` vẫn là chỗ
xếp nhiều người vào một ca. **Bỏ một phân công không xoá những ngày nó đã phủ**: phân công bắt đầu
trước hôm nay của công ty (§9.8) được khép ở hôm qua (`validTo`), chỉ phân công bắt đầu từ hôm nay
trở đi mới bị xoá, vì ngày đã dựng đọc ca từ chính dòng ấy và một lần dựng lại sau khi xoá làm mất
phút muộn, về sớm và tăng ca của mọi ngày nó phủ. **Mỗi người mỗi ngày chỉ bắt đầu một ca**:
`(employeeId, validFrom)` là khoá duy nhất, phân công thứ hai cùng ngày bắt đầu nhận
`SHIFT_ALREADY_ASSIGNED`, và lượt xếp hàng loạt bỏ qua người ấy (`ALREADY_ON_SHIFT`) — hai dòng cùng
ngày bắt đầu thì bảng công và lịch ca của tôi có thể mỗi bên chọn một dòng.

**Sổ toàn công ty vẫn cần trang riêng, và nó không thay tab.** `Tài sản` trả lời *cái máy này
đang ở đâu*, tab tài sản trả lời *người này đang cầm gì* — cùng một bảng, hai câu hỏi ngược
chiều, và ai cũng hỏi cả hai. `Nhận việc` trả lời *việc nào quá hạn trên toàn nhánh*, tab nhận
việc trả lời *người này còn thiếu bước nào*.

**Mỗi vai có đúng một danh sách trang, và danh sách ấy khai ở một chỗ.** Bảng dưới là nguồn duy
nhất; `frontend/lib/nav.ts` là bản thi hành của nó.

| Trang | ADMIN | HR | PAYROLL | MANAGER | EMPLOYEE | VIEWER |
|---|:-:|:-:|:-:|:-:|:-:|:-:|
| `Tôi` (5 trang tự phục vụ) | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| `Chờ duyệt` | ✓ | ✓ | ✓ | ✓ | – | – |
| `Danh bạ` | ✓ | ✓ | ✓ | ✓ | – | – |
| `Cây tổ chức` | ✓ | ✓ | – | ✓ | – | – |
| `Phòng ban` (sửa ngay trên `Cây tổ chức`) | ✓ | ✓ | – | – | – | – |
| `Chức danh` | ✓ | ✓ | – | – | – | – |
| `Pháp nhân` | ✓ | – | – | – | – | – |
| `Phụ cấp` | ✓ | ✓ đọc | ✓ | – | – | – |
| `Bảng công` · `Chấm công` | ✓ | ✓ | ✓ | ✓ | – | – |
| `Đơn từ` (sổ toàn bộ, mọi loại) | ✓ | ✓ | ✓ bàn lương | ✓ | – | – |
| `Tài sản` (sổ cấp phát và thu hồi) | ✓ | ✓ | – | – | – | – |
| `Nhận việc` (danh sách việc chưa xong) | ✓ | ✓ | – | ✓ | – | – |
| `Nhật ký` (§9.24) · `Tài khoản` (§9.4) | ✓ | – | – | – | – | – |
| `Ca làm` | ✓ | ✓ | – | – | – | – |
| `Báo cáo` | ✓ | ✓ | ✓ | – | – | – |
| `Kỳ lương` · `Chính sách lương` | ✓ | ✓ đọc | ✓ | – | – | – |
| `Tổng quan` (việc của bàn nhân sự cho `ADMIN`, `HR`; kỳ đang mở cho `PAYROLL`) | ✓ | ✓ | ✓ | – | – | – |
| `Kiosk` | ✓ | – | – | – | – | – |
| `Tài liệu của tôi` | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| `Tài liệu` (phát hành, hồ sơ còn thiếu) | ✓ | ✓ | – | – | – | – |
| `Cài đặt` | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| `Thông báo` (§9.21.4 — mở từ chuông trên thanh trên, và một dòng trong nhóm *Thiết lập*) | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |

**Việc của bàn nhân sự trên `Tổng quan` không phải của người trông máy.** Thẻ ấy liệt kê hợp
đồng sắp hết hạn, người sắp hết thử việc và ngày lệch giờ hôm nay — ba thứ §9.18 mục 1 và 2 giao
cho HR, kèm câu "danh sách phải mở được từ trang chủ". Xếp nó vào nhóm thiết bị và khoá cho mỗi
`ADMIN` là giấu công việc của một vai khỏi chính vai ấy. Thẻ *Kiosk* trên cùng trang
**vẫn chỉ `ADMIN` thấy**, còn luồng sự kiện trực tiếp nằm ở trang `Kiosk` (§9.10): một trang phục vụ ba vai thì phần nào của vai nào hiện
theo vai ấy, chứ không phải cả trang mở hoặc cả trang đóng.

**Số lượt chấm công theo người chỉ có một trang, và đó là `Chấm công`.** `Báo cáo` từng vẽ lại
cùng con số từ cùng endpoint với ít cột hơn và không có đường bấm vào một người. Hai trang trả
lời một câu hỏi thì trang yếu hơn không phải là lựa chọn thứ hai, nó là **chỗ người ta dừng lại
trước khi thấy trang đúng**. §9.15 chia ba loại màn hình có lý do: đếm lượt quẹt của từng người
là **tra cứu**, còn `Báo cáo` giữ thứ đúng nghĩa báo cáo — chuyên cần và chi phí lương qua sáu
tháng gần nhất, biến động bảo hiểm, D02-LT, lượt gộp theo tháng. Một tháng chọn một lần ở đầu
trang áp cho mọi phần; mỗi con số mang đơn vị và kỳ của nó (§9.12 luật 4), và mỗi dòng của một
tháng hay một kỳ mở đúng trang tra cứu của tháng hay kỳ ấy.

**`Chờ duyệt` là hộp thư, `Đơn từ` là sổ, và hai cái trả lời hai câu hỏi khác nhau.** Hộp hỏi
*cái gì đang đợi tôi* — nó lọc theo **người duyệt là tôi** và chỉ chứa thứ còn treo. Sổ hỏi
*nhánh của tôi đã xin những gì* — nó lọc theo **phạm vi nhìn thấy** và chứa mọi trạng thái, kể
cả đơn đã quyết từ năm ngoái. Đặt mặc định của sổ ở *đang chờ* là biến nó thành hộp thứ hai:
cùng một danh sách hiện ở hai mục thanh bên, và người trực phải đoán mục nào mới là mục thật.
Sổ mặc định **mọi trạng thái**.

**Đơn không có ai trả lời được thì rơi về bàn nhân sự, không rơi ra ngoài.** Người chưa được gắn
quản lý vẫn xin nghỉ được, mà cây tổ chức thì luôn có lúc thủng — người mới, người vừa chuyển bộ
phận, trưởng nhóm vừa nghỉ. Chỗ thủng còn có dạng khó thấy hơn: người ấy **có** quản lý, nhưng quản
lý không có đăng nhập, hay đăng nhập ấy đã khoá. Nếu hộp chỉ lọc *người duyệt là tôi* thì cả hai loại
đơn nằm trong hộp của **không ai**: chúng vẫn là `PENDING` trước mắt người xin, không ai được báo, và
lời nhắc đơn treo cũng không tới được ai. Đó là hỏng **mở** — hệ nhận một việc nó không có đường xử
lý, rồi nói với người xin là đang chờ.

Nên hộp của `ADMIN` và `HR` chứa thêm ba loại đơn: đơn chưa có người duyệt; đơn có người duyệt mà
người ấy **không có đăng nhập đang dùng** — xét lúc đọc, nên một đăng nhập bị khoá sau khi đơn đã gửi
cũng đưa đơn về bàn, và nghĩa đầy đủ của chữ ấy ở §9.21.4; và đơn đã chờ một quản lý tới 7 ngày
(§9.17 mục 12). Tin báo đi tới đúng những người thấy đơn trong hộp (§9.21.4), và ai quyết trước thì
đơn đóng cho mọi người. §9.4 vốn đã giao
`HR` quyền trên nghỉ phép, nên đây là đưa đơn về đúng người đã có thẩm quyền chứ không phải mở thêm
quyền cho ai. **Luật 2 vẫn nguyên**: người xin không phải người duyệt, và một người nhân sự tự xin
thì đơn ấy vẫn cần một người nhân sự khác quyết.

**Đơn đi theo cây hay đi thẳng về bàn là do thông tin cần để quyết, không do chức danh.** Hai
loại đơn hỏi hai câu khác hẳn nhau, và người trả lời được câu này thường mù câu kia:

| Loại đơn | Câu người duyệt phải trả lời | Ai có dữ liệu ấy | Đường đi |
|---|---|---|---|
| Nghỉ phép, tăng ca, công tác | *người này vắng thì ai gánh việc* | quản lý trực tiếp | **theo cây**, thủng thì về bàn nhân sự |
| Tạm ứng lương | *lương bao nhiêu, còn nợ tạm ứng nào, kỳ sau trừ có âm không* | bàn giữ lương | **thẳng về bàn** |

Cây tổ chức không trả lời được câu thứ hai, và đó không phải chuyện phân cấp mà là chuyện quyền
đọc: bảng trang trên kia **không xếp `MANAGER` vào `Kỳ lương`**, mọi đường đọc lương đều đóng
với vai ấy. Giao một khoản tiền cho người mà hệ thống cố ý giấu số liệu là bắt họ quyết trong
lúc bị bịt mắt, rồi ghi tên họ vào nhật ký như thể họ đã cân nhắc.

Nên **tạm ứng lương không có người duyệt riêng**: đơn không mang `approverId`, nó về thẳng bàn.
`HR` quyết vì §9.4 cho `HR` đọc kỳ lương; `PAYROLL` chi vì `PAYROLL` là vai giữ tiền. **Hai bàn
khác nhau trên cùng một khoản tiền** — thứ §9.4 đòi khi tách `PAYROLL` khỏi `HR` — và có được
nó mà không thêm một trạng thái nào, vì duyệt và chi vốn đã là hai bước.

**Tạm ứng ra khỏi phạm vi theo cây.** Quản lý không thấy đơn tạm ứng của cấp dưới. Giữ nó trong
cây là sai hai lần cùng lúc: bày một con số riêng tư của người khác, và bày một hàng đợi mà vai
ấy bấm gì cũng bị từ chối — đúng cái Luật 1 dưới đây cấm.

**Một đơn quyết ở hộp hoặc ở trang chi tiết, không quyết ở sổ.** Hộp cho quyết nhanh vì ở đó
mọi dòng đều đang đợi chính người đang nhìn; sổ thì phần lớn dòng không phải việc của họ, nên
một hàng nút duyệt trên mỗi dòng là mời bấm nhầm. Sổ **bấm vào được**: dòng mở tấm xem ngay trên
sổ, và việc đang chờ có đường sang đúng dòng ấy trong hộp, nơi có đủ bối cảnh để quyết. Một sổ
không bấm vào được thì lỗi nặng hơn cả thiếu nút: nó bày ra thứ đang treo rồi không cho làm gì với
nó, mà nơi duy nhất làm được lại **không có đường nào dẫn tới**.

**Sổ đơn từ giữ mọi việc người ta nộp lên bàn, mỗi bảng một tab.** Sáu bảng giữ những việc ấy:
`Request` (nghỉ phép, tăng ca, giải trình công, công tác, làm từ xa), `ProfileChange`, `Dependent`,
`Certificate`, `SalaryAdvance` và `PayslipDispute`. Hộp chờ duyệt chia chúng thành hàng đợi, mà hàng
đợi chỉ giữ việc đang chờ: quyết xong là việc rời mọi màn của bàn, chỉ còn trong nhật ký. Nên sổ có
một tab cho mỗi bảng, cùng thứ tự với hộp, và tab nào cũng mang **mọi trạng thái**. Tab *Đơn từ*
lọc theo năm loại của `Request` — gọi cả sổ theo loại đông nhất là dạy người dùng rằng bốn loại kia
nằm ở đâu đó khác, nên tên sổ nói đúng thứ nó chứa. Một tab chỉ hiện cho vai có hàng đợi ấy: năm
bảng kia là dữ liệu lương nên đọc theo `deskOrSelfEmployeeIds` (§9.4), và một tab chỉ chứa đơn của
chính trưởng phòng là một tab thừa. Vì thế `PAYROLL` cũng mở sổ — khiếu nại, tạm ứng chờ chi và
người phụ thuộc là hàng đợi của chính bàn lương — nhưng không có tab *Đơn từ*, vì sổ `Request` theo
cây chỉ trả cho `ADMIN`, `HR`, `MANAGER`.

**Sáu tab dùng chung một khung, nên đổi tab không phải học lại cách đọc.** Cột theo đúng thứ tự:
*Người gửi* (tên trên mã) · *Phòng ban* · hai cột của riêng loại đơn · *Ngày gửi* · *Trạng thái* ·
*Người quyết* (tên trên ngày quyết; rỗng khi chưa ai quyết, hay khi người gửi tự rút). Hai cột riêng
là: đơn từ — loại đơn trên khoảng ngày, và mức; khiếu nại — khoản lương trên kỳ, và nội dung; giấy
xác nhận — loại giấy, và mục đích; sửa thông tin — mục, và thay đổi; người phụ thuộc — tên trên quan
hệ, và tháng bắt đầu; tạm ứng — số tiền, và lý do. Người quyết của tạm ứng là bàn duyệt, không phải
bàn chi. Danh sách của cả sáu bảng trả tên người quyết ngay trên dòng, đọc một lượt cho cả trang
(§9.10), vì một cột phải mở từng đơn mới biết ai quyết là một cột không ai đọc. Bấm dòng nào cũng mở
tấm xem của chính loại ấy ngay trên sổ — tab *Đơn từ* cũng vậy, không rời sổ sang trang chi tiết —
và tấm xem không quyết (đoạn trên): việc đã xong hiện đúng kết quả của nó, việc đang chờ hiện nút
sang hộp khi người xem giữ hàng đợi ấy, riêng đơn từ khi chính người xem được quyết đơn ấy. Đổi thứ
tự bằng tiêu đề *Ngày gửi* ở mọi tab; tab *Đơn từ* sắp thêm được theo ngày bắt đầu. Năm tab sau dùng
chính bảng và tấm xem của hàng đợi cùng loại (`components/requests/queues.tsx`) ở chế độ sổ. Trang
`/leave/[id]` vẫn là trang của một đơn từ, nơi thông báo và hộp xem trước ở trang nhà dẫn tới.

**Tab nào của sổ cũng xuất CSV theo đúng bộ lọc đang mở.** Một sổ chỉ xem được thì cuối tháng người
ta vẫn chép tay sang Excel, và chép tay là chỗ sai. Mỗi bảng có route `…/export` nhận chính bộ lọc
của danh sách và dựng điều kiện bằng chính hàm của danh sách, phạm vi §9.4 gồm trong đó, nên file
không bao giờ có dòng mà sổ không hiện. Route chỉ mở cho vai giữ hàng đợi của tab (`QUEUE_DESKS`;
tạm ứng là hai bàn duyệt và chi), như tab chỉ hiện cho vai ấy. Cột của file là cột của tab tách
thành từng giá trị: mã, tên, phòng ban, các giá trị của hai cột riêng, ngày gửi, trạng thái, người
quyết, ngày quyết và lời ghi khi quyết. File không mang thứ sổ không hiện: người phụ thuộc không có
ngày sinh, số giấy tờ hay mã số thuế. Trần 50.000 dòng như tab *Đơn từ*, hạn mức `heavy`, và mỗi lần
tải để lại một dòng `export.*` (§9.24 luật 7).

**Vệt điều hướng nằm ở thanh trên, như product header của Cloudflare.** Nó dựng từ chính bảng
này: nhóm, rồi mục, rồi tab hay trang con, rồi tên bản ghi đang mở — tên ấy do chính trang báo
lên, vì chỉ trang biết mình đang mở ai. Vì vệt đọc bảng nên nó không bao giờ chỉ tới chỗ vai
đang xem không vào được, và vì nó nằm ở khung ngoài nên không trang nào phải nhớ tự vẽ. Trước khi
có nó, tám trang con có ba kiểu nút `←` tự chế và ba trang không có đường về nào ngoài nút back
của trình duyệt.

**Vệt có ở mọi trang.** Ở trang cha nó chỉ còn nhóm và tên mục, và vẫn đáng giữ: nó là chỗ mắt
tìm câu *tôi đang ở đâu* ở đúng một vị trí trên mọi màn, như tên zone trên thanh trên của
Cloudflare. Trên điện thoại vệt nhường chỗ cho ô tìm kiếm, và trang con có nút quay về mục cha
ngay trên tiêu đề.

**Bảng này canh ở đường dẫn, không chỉ canh ở thanh bên.** Ẩn một mục khỏi menu mà vẫn phục vụ
trang cho ai gõ đúng URL là làm được **một nửa** của luật 1: người ta không nhìn thấy lối vào,
nhưng lối vào vẫn mở. Và cái URL ấy không cần ai gõ — nó **tự ở lại**: đăng xuất khỏi một vai
rồi đăng nhập bằng vai hẹp hơn thì trình duyệt vẫn đứng nguyên chỗ cũ. Nên thanh bên và bộ canh
đường đọc **cùng một bảng**: đường đi tới không nằm trong danh sách của vai đang đăng nhập thì
thay bằng trang nhà của chính vai ấy.

**Một trang cụ thể được xét bằng dòng của chính nó.** `Thêm nhân viên` (`/employees/new`) nằm dưới
`Danh bạ` về đường dẫn nhưng hẹp hơn về vai, nên phép so phải lấy **tiền tố dài nhất** khớp được,
không lấy tiền tố đầu tiên — lấy cái đầu tiên thì một quản lý vào được `Thêm nhân viên` qua đúng
cái quyền cho họ xem `Danh bạ`.

**Trang nào không có dòng nào trong bảng thì không mở được.** Đó là chủ ý: thêm một trang mà
quên xếp nó vào bảng thì nó không chạy, thay vì chạy cho tất cả mọi người. Bảng là nguồn duy
nhất, và một trang không có trong nguồn duy nhất là một trang chưa được quyết định.

**Đăng nhập xong thì về trang nhà của vai, không về một địa chỉ cố định.** `Tổng quan` là màn
của `ADMIN`; đẩy mọi vai về đó là mời năm trong sáu vai vào một trang không phải của họ ngay ở
bước đầu tiên. Trang nhà là **mục đầu tiên trong danh sách của chính vai ấy**, nên nó tự đúng
khi bảng đổi, và không có danh sách thứ hai để quên cập nhật.

**Hai luật giữ cho bảng này không mục.**

**Luật 1 — một trang chỉ vào danh sách của một vai khi vai ấy *làm được gì đó* trên trang.** Vai
đọc được nhưng bấm gì cũng bị từ chối thì trang ấy là một lời mời đi vào ngõ cụt. Khi cả trang
chỉ để đọc với một vai — như `Kỳ lương` với `HR` — thì **các nút ghi ẩn đi theo vai**, chứ
không hiện ra để trả `403`.

**Luật 2 — một thứ chờ quyết định thì nằm ở `Chờ duyệt`, không nằm trên trang tự phục vụ.** Đơn
từ, khiếu nại phiếu lương, giấy xác nhận, đổi thông tin cá nhân, người phụ thuộc, **tạm ứng chờ
duyệt**, **tạm ứng chờ chi** và lượt chấm công chờ duyệt (§9.8) — cả tám hàng đợi về một hộp. Để hộp duyệt ở ngay trang người lao
động gửi đơn thì **cùng một việc có hai địa chỉ**, và người trực hộp phải nhớ hôm nay còn phải mở
thêm trang nào nữa. Trang tự phục vụ chỉ gửi và theo dõi; nó không quyết.

**Danh sách tám này là danh sách đóng, và mỗi hàng đợi trừ lượt chấm công (§9.8) có tin ở cả hai đầu.** Một đường `decide` ở
backend mà không có hàng đợi tương ứng trong hộp là một đơn **treo vĩnh viễn**: người gửi thấy
*đang chờ*, người duyệt không thấy gì, và không có màn hình nào nói rằng có việc bỏ sót — đơn tạm
ứng đứng mãi ở `PENDING` thì phép trừ tạm ứng của kỳ lương cũng không bao giờ chạy. Một hàng đợi có
mà không có tin thì hỏng nhẹ hơn nhưng cùng kiểu: người phụ thuộc chờ duyệt, tạm ứng đã duyệt chờ
chi, nằm đó tới khi có ai tình cờ mở đúng tab. Nên thêm một đường quyết định là thêm, trong cùng
commit, **một hàng đợi, một việc cho bàn nhận nó, và một tin cho người gửi khi có kết quả**
(§9.21.4). Tạm ứng có hai bước thì có hai việc — duyệt rồi chi — và người xin được báo ở cả hai.
Hàng đợi cho người trực mở ra thấy; việc và tin cho người không mở trang ấy hôm nay.

### 9.16 Các phân hệ mở rộng: quyết định đáng ghi trước

Không mô tả lại từng tính năng — chỉ ghi chỗ dễ làm sai.

**Tài liệu và chính sách (9).** Văn bản có **phiên bản**, và xác nhận đã đọc gắn vào **đúng
phiên bản** người ta đã đọc. Gắn vào tên tài liệu là mất khả năng chứng minh ai đã đọc bản nào
— thứ duy nhất có giá trị khi có tranh chấp.

**Chữ "tài liệu" che mất hai việc ngược chiều nhau, và chúng không dùng chung một bảng.**

| Chiều | Là gì | Câu hỏi phải trả lời | Bảng |
|---|---|---|---|
| Công ty → người | nội quy, chính sách, sổ tay | "ai chưa đọc bản mới nhất" | `Document`, `DocumentVersion`, `DocumentAck` |
| Người → công ty | CCCD, bằng cấp, giấy khám sức khoẻ | "ai chưa nộp cái gì" | `PersonnelFileType`, `PersonnelFile` |

Gộp lại thì được một bảng có nửa số cột luôn rỗng ở mỗi dòng. Nội dung một bản nội quy là thứ
công ty **sở hữu và sửa**, nên nó cần phiên bản; một tờ bằng đại học thì không có phiên bản,
nó chỉ có "đã nhận chưa" và đôi khi "hết hạn ngày nào". Hai câu hỏi khác nhau thì hai hình dạng
dữ liệu khác nhau.

**Chiều 1 — xác nhận gắn vào `versionId`, không bao giờ gắn vào `documentId`.** Đây không phải
chi tiết cài đặt, nó **là** tính năng: phát hành bản 2 thì mọi xác nhận của bản 1 vẫn còn
nguyên giá trị cho bản 1, và cả công ty trở lại trạng thái *chưa đọc bản 2*. Nếu xác nhận gắn
vào tên tài liệu thì sửa một dòng trong nội quy xong, ai cũng vẫn "đã đọc" — và tờ giấy ấy
chứng minh đúng một điều: không có gì.

**Bản đã phát hành là bất biến.** Sửa nội dung nghĩa là phát bản kế tiếp, không phải ghi đè.
Một văn bản sửa được sau lưng người đã ký nhận thì không khác gì không có.

**Ai phải đọc cái gì: khớp thì phải đọc, không khớp thì không nhìn thấy.** `Document` mang
`departmentId` và `jobTitleId`, cả hai đều được phép rỗng, và **rỗng nghĩa là mọi người**. Một
người phải đọc khi từng ô hoặc rỗng hoặc trùng với họ. Đây cố ý **không** dùng luật "cụ thể
nhất thắng" của mẫu onboarding (§9.16 mục 10): mẫu onboarding chọn **một** bản để sinh ra danh
sách việc, còn nội quy thì chồng lên nhau — nội quy chung và nội quy phòng thí nghiệm đều phải
đọc, không cái nào thay cái nào.

**Chiều 2 — cái hệ theo dõi là *đã nhận*, không phải *bản scan*.** Với CCCD và bằng cấp thì thứ
có giá trị pháp lý là bản giấy nằm trong tủ hồ sơ; một file ảnh không thay được nó. Nên
`PersonnelFile` là **một biên lai**: ai nhận, ngày nào, ghi chú gì, và hạn dùng nếu loại giấy
ấy có hạn. Ô đính kèm file **chưa có cột**, vì chưa có nơi lưu (§4.8 còn đang bỏ ngỏ) và một
cột không ai ghi vào là một lời hứa nằm trong schema.

**"Còn thiếu" là một phép trừ, không phải một cột trạng thái.** Người đang làm × loại giấy bắt
buộc, trừ đi những biên lai đã có, cộng thêm những biên lai đã quá hạn. Giữ thêm một cột
`complete` trên `Employee` là tạo ra thứ phải đồng bộ mỗi khi ai đó thêm một loại giấy bắt
buộc mới — và nó sẽ lệch đúng vào lúc cần đọc.

**Onboarding / offboarding (10).** Mẫu danh sách việc theo chức danh và phòng ban, sinh ra bản
thể hiện có người phụ trách và hạn. **Việc nào thì người phụ trách nó đánh dấu xong**: bàn nhân sự (`ADMIN`, `HR`) đánh dấu được mọi việc của người trong phạm vi mình, còn lại mỗi người chỉ đánh dấu việc mình phụ trách — người mới việc `SELF` của chính mình, quản lý việc `MANAGER` ghi tên mình —; việc của người khác trả `403 TASK_NOT_YOURS`, việc ngoài phạm vi trả `TASK_NOT_FOUND`, và người đang nhận hay nghỉ việc không đánh dấu được việc của vai khác trong danh sách của chính mình (`SELF_DECISION`, §9.4).
**Offboarding chạy ngược lại, và kỳ lương cuối không chốt lặng lẽ khi nó còn dở**: người nghỉ trong kỳ còn giữ tài sản là mục `LEAVERS_HOLDING_ASSETS` của danh sách kiểm trước khi chốt, vì phiếu cuối là chỗ cuối cùng còn đối trừ được; chốt đè mục ấy được, nhưng như mọi mục treo, người chốt phải xác nhận và ghi lý do (§9.18 mục 4).

**Tài sản (11).** Mỗi lần cấp và thu là một **bản ghi chuyển giao**, không phải sửa ô `holder`.
Câu hỏi "cái máy này từng qua tay ai" chỉ trả lời được nếu lịch sử là dòng chứ không phải ô.

**Đánh giá và mục tiêu (12).** Chu kỳ đánh giá **đóng băng** bảng lương và chức danh tại thời
điểm chốt, vì một bản đánh giá đọc lại sau hai năm phải nói đúng bối cảnh lúc đó.

**Đào tạo (13).** Chứng chỉ có **hạn**, và hạn phải sinh ra nhắc nhở. Một chứng chỉ an toàn lao
động hết hạn mà không ai biết là rủi ro pháp lý, không phải thiếu sót dữ liệu.

**Tuyển dụng (14).** Ứng viên **không phải** nhân viên và không nằm chung bảng. Chuyển thành
nhân viên là một phép chuyển có chủ đích, sinh `Employee` mới và để lại liên kết ngược.

**Khảo sát (15).** Khảo sát ẩn danh phải **thật sự** ẩn danh: lưu câu trả lời tách khỏi người
trả lời, và không lưu thứ gì đủ để ghép lại. Nửa vời ở đây tệ hơn không làm, vì nó hứa một điều
không giữ được.

**Phân tích (16).** Mọi con số đọc từ bảng tổng hợp đã dựng sẵn, không đọc từ bảng giao dịch.
Đây là §9.9 luật 1 nói lại ở tầng báo cáo.

### 9.17 Mười hai việc người lao động thật sự cần

Danh sách này không suy từ bảng tính năng của phần mềm khác. Nó là những câu người ta hỏi HR
qua tin nhắn, và mỗi câu chưa có chỗ trả lời là một lần HR phải trả lời tay.

**1. Giải trình công.** Máy hỏng, quên quẹt, đứng sai góc, đi công tác — ngày đó thành vắng mặt
và **trừ vào lương**. Đây là thiếu sót nặng nhất của một hệ chấm công không có cổng: người bị
trừ không có đường tự sửa. Cần đơn giải trình có ảnh hoặc lý do, gửi tới cấp trên, duyệt xong
thì ghi vào `AttendanceDay` **kèm dấu là đã sửa** (§9.8) — không bao giờ ghi đè con số máy đo.

**2. Đăng ký tăng ca trước, không xin sau.** Luật lao động đòi tăng ca có sự đồng ý; thực tế
phần mềm đòi nó có **duyệt trước**, nếu không thì mọi phút ở lại muộn đều thành tăng ca và bảng
lương mất kiểm soát. Nên phút ngoài ca chỉ thành tiền khi khớp một đăng ký đã duyệt.

**Khớp thế nào, nói rõ bằng một công thức.** Mỗi ngày trả **`min(phút máy đo, phút được duyệt
cho ngày đó)`**, và một đăng ký trải nhiều ngày thì số phút của nó **chia đều cho số ngày nó
phủ**. Hai vế của phép `min` chặn hai chiều lạm dụng khác nhau: không ai được trả nhiều hơn số
đã duyệt, và cũng không ai được trả cho giờ mình không thật sự ở lại. Ngày không có đăng ký nào
phủ thì **tăng ca bằng không**, dù máy có đo được bao nhiêu.

Chia đều là một lựa chọn, không phải sự thật — người ta có thể ở lại bốn tiếng hôm thứ Hai và
không tiếng nào hôm thứ Ba. Nhưng cách còn lại là bắt người duyệt nhập số phút cho từng ngày,
và một biểu mẫu như vậy thì không ai điền. Ai cần chính xác theo ngày thì gửi mỗi ngày một
đăng ký, và công thức trên tự ra đúng.

**3. Công tác và làm từ xa.** Cùng lý do với mục 1, nhưng đăng ký **trước** chứ không giải trình
sau. Ngày đã đăng ký thì kiosk không thấy mặt cũng không tính vắng.

**4. Phiếu lương phải tự giải thích được.** Câu hỏi thật không phải "tháng này bao nhiêu" mà
*"sao tháng này ít hơn tháng trước"*. Nên phiếu lương hiện **chênh lệch so với kỳ trước theo
từng khoản**, và khoản nào đổi thì nói vì sao: nghỉ không lương ba ngày, thêm một người phụ
thuộc, chạm trần bảo hiểm. Không có phần này thì mỗi kỳ lương là một đợt tin nhắn cho HR.

**5. Giấy xác nhận công tác và xác nhận thu nhập.** Vay ngân hàng, làm visa, đăng ký học. Tự
xin trong cổng, HR duyệt, hệ sinh văn bản có số hiệu và lưu lại đã cấp cho ai. **Giấy đã cấp nói
đúng điều nó nói ngày cấp**: lúc cấp, phòng ban, chức danh và loại hợp đồng được chụp vào chính
giấy (`Certificate.facts`), nên chuyển phòng hay ký hợp đồng mới về sau không đổi một tờ giấy đã nằm
ở ngân hàng; giấy cấp khi chưa có bản chụp thì in theo hồ sơ hiện tại. Giấy thu nhập chỉ kể phiếu
lương đã phát trước hoặc đúng lúc cấp, và ngày cấp in theo ngày nghiệp vụ của công ty (§9.8).

**6. Đổi thông tin cá nhân phải qua duyệt — nhất là số tài khoản.** Cho sửa thẳng số tài khoản
là mở đúng cánh cửa mà kẻ chiếm tài khoản cần. Đổi tài khoản ngân hàng là **đơn có duyệt**, có
thông báo về email cũ, và không có hiệu lực với kỳ lương đang chạy.

Câu trên chỉ thành thật khi có đủ bốn luật dưới đây. **Bỏ một luật thì ba luật còn lại thành
trang trí**, vì kẻ chiếm tài khoản đi vòng qua chỗ hở chứ không đi vào chỗ đã khoá.

**Luật 1 — không có cửa sau.** `PATCH /employees/:id` **không nhận** `bankAccount` và
`bankName`. Đặt lần đầu là lúc mở hồ sơ; đổi về sau chỉ có một đường là đơn. Còn để nhân sự
sửa thẳng thì chốt chặn này chỉ chặn đúng người ngay thẳng, và kịch bản đáng sợ nhất — **tài
khoản nhân sự** bị chiếm, không phải tài khoản nhân viên — đi thẳng qua cửa sau đó.

**Luật 2 — người xin không phải người duyệt.** Nhân viên tự xin thì đã có người khác duyệt sẵn;
nhân sự xin hộ mà tự duyệt thì không còn con mắt thứ hai nào. Nên `askedById` khác
`decidedById`, không có ngoại lệ cho vai nào.

**Luật 3 — địa chỉ báo tin chốt lúc xin, không chốt lúc duyệt, và đổi địa chỉ liên lạc cũng
là đơn có báo tin.** Thiếu nửa sau, chuỗi tấn công tự vá: chiếm tài khoản → đổi email (im lặng)
→ đổi số tài khoản → thư cảnh báo bay vào hòm thư của chính kẻ chiếm. Chốt lúc xin còn giữ
thêm một chuyện: hai đơn gửi sát nhau thì thư vẫn về địa chỉ có trước cả hai. Thư **nói việc
gì vừa đổi và đổi lúc nào, không chép giá trị mới** — địa chỉ cũ có thể đã cũ tới mức thuộc về
người khác, và lúc ấy thư cảnh báo lại thành thư rò rỉ. Đơn đổi địa chỉ liên lạc được duyệt thì
email đăng nhập của tài khoản gắn hồ sơ đổi theo (§9.4): mỗi người một địa chỉ, nên thư cảnh báo và
thư đăng nhập không bao giờ đi hai nơi.

**Luật 4 — kỳ đã chốt giữ nơi nhận của chính nó** (§9.6). Nhờ luật này, một đơn đã duyệt ghi
vào hồ sơ **ngay**, không phải nằm chờ kỳ lương đóng: phần cần đóng băng đã đóng băng ở chỗ
đúng của nó, nên hồ sơ không bao giờ phải nói dối về chính mình.

**7. Một chỗ xem mọi đơn của tôi.** Nghỉ phép, tăng ca, giải trình, đổi thông tin — cùng một
danh sách, cùng một cách hiện trạng thái. Rải mỗi loại một trang là bắt người ta nhớ mình đã
gửi cái gì ở đâu.

**8. Lịch ca của tôi, xem trước được.** Người làm ca cần biết tháng sau mình vào ca nào để sắp
xếp việc nhà. Ca phân xong mà chỉ HR thấy thì phân ca vô dụng.

**9. Số dư phép **tại một ngày**, không phải hôm nay.** Câu hỏi luôn là "nếu tôi nghỉ tuần sau
thì còn mấy ngày", nên ô số dư phải tính theo ngày người ta chọn, kể cả đơn đang chờ.

**10. Quyết toán thuế cuối năm.** Bản kê thu nhập cả năm và thuế đã nộp, cộng đường đăng ký
người phụ thuộc. Cả hai đều đang là việc HR làm tay cho từng người.

**11. Khiếu nại phiếu lương thành hồ sơ, không thành tin nhắn.** Có kênh chính thức, có hạn trả
lời, có kết quả lưu lại. Một tranh chấp lương giải quyết qua tin nhắn là một tranh chấp không
chứng minh được về sau.

**Khiếu nại gắn vào phiếu, có thể gắn vào một dòng.** Câu hỏi thật không phải "tháng này sai"
mà "dòng tăng ca này sai", nên bản ghi mang `payslipId` và mã dòng nếu người ta chỉ được. Trả
lời rồi thì cả hai vế nằm cạnh nhau: con số bị hỏi và câu trả lời cho đúng con số ấy.

**Hạn trả lời cắn ở lần chốt kỳ sau, không nằm im trên một cột.** Một cái hạn không ai cảm
thấy là một cái hạn trang trí — và im lặng chính là thứ người ta bức xúc nhất (mục 12). Nên
khiếu nại còn mở mà quá hạn **hiện trong danh sách kiểm trước khi chốt kỳ**, chỗ đã có sẵn
luật "chốt đè lên mục còn mở thì ghi tên người chấp nhận" (§9.18). Không có ai bị phạt; chỉ có
một người phải ký tên vào việc bỏ qua.

**Kết quả là tiền, không phải chữ.** Chấp nhận khiếu nại mà kèm số tiền thì sinh luôn
`RetroAdjustment` trong cùng một giao dịch, và bản ghi khiếu nại giữ id của nó. §9.6 cấm mở lại
kỳ đã chốt, nên khoản chênh đi vào kỳ sau như mọi khoản truy lĩnh khác. **Chấp nhận mà không
đính gì vào là một lời hứa, không phải một hồ sơ.** Mã của khoản ấy chỉ gồm chữ in hoa, số và
gạch dưới, mặc định `DISPUTE`, và không bao giờ là `CARRY`: mã ấy là của phần âm chuyển kỳ (§9.6),
mà lượt thường trừ sau thuế chứ không trả.

**Phiếu đã phát không bao giờ đổi số vì một khiếu nại.** Kể cả khi khiếu nại đúng. Con số cũ là
thứ đã gửi cho người ta, và một bản ghi tự sửa sau lưng thì không chứng minh được gì (§9.6).

**12. Biết việc của mình đang ở đâu.** Thông báo khi việc mình gửi lên được duyệt, bị từ chối, hay
**nằm quá lâu không ai động tới** — cái thứ ba là cái người ta bức xúc nhất và phần mềm hay quên
nhất. "Việc" ở đây là mọi thứ gửi vào một hàng đợi của hộp chờ duyệt: đơn từ, tạm ứng, giấy xác
nhận, đổi thông tin, người phụ thuộc, khiếu nại phiếu lương.

**"Quá lâu" phải là một con số cho từng hàng đợi, không phải một cảm giác.** Việc còn chờ được đếm từ
lúc gửi, và một lượt quét hằng ngày nhắc ở **mốc**: đơn từ ở 3, 7 và 14 ngày; tạm ứng, giấy xác nhận,
đổi thông tin và người phụ thuộc ở 3 và 7; khiếu nại theo hạn trả lời của chính nó — một ngày trước
hạn, và khi đã quá hạn. Bảng đủ nằm ở §9.21.4, và trong code ở `notice-kinds.ts` (§4.9). Mốc chứ không
phải nhắc mỗi ngày: nhắc mỗi ngày là thứ người ta tắt sau tuần đầu, và một thông báo bị tắt thì im
lặng y như không có. Đơn đã chờ một quản lý tới mốc 7 thì bàn nhân sự vào nhóm của việc ấy (§9.15):
một tuần không ai trả lời là lúc người có thẩm quyền thứ hai phải biết, và ai quyết trước thì việc
đóng cho cả hai.

**Mốc là *đã qua*, không phải *đúng hôm nay*, và mỗi mốc nói đúng một lần.** Lượt quét lấy mốc cao
nhất mà việc đã vượt qua, và chỉ nói khi mốc ấy lớn hơn mốc đã nói lần trước — `NoticeItem.lastMark`,
giành bằng một câu `UPDATE` có điều kiện (§9.23 luật 3). Hai hệ quả, đều cần: một ngày máy chủ tắt
không làm mất mốc, hôm sau vẫn nói đúng một lần; và hai lượt quét chạy song song chỉ một lượt thắng.
Còn câu "nhắc mấy lần rồi" thì dòng thông báo tự trả lời bằng `remindCount`.

**Một việc một dòng, nổi lại ở mỗi mốc.** Tới mốc thì dòng của việc ấy trong chuông từng người nhận
thành chưa đọc lần nữa, ra khỏi chỗ cất, và đẩy lại với cùng thẻ, nên màn khoá thay tin cũ chứ không
chồng thêm. Ba mốc mà ba dòng là ba lần cùng một câu trong chuông, và người ta đọc dòng thứ ba như
lỗi của hệ.

**Một lần quá hạn nói với hai phía, và nói hai câu khác nhau.** Người duyệt thấy việc nổi lại, vì
việc vẫn nằm ở họ. Người gửi nhận `REQUEST_STALLED` — cũng một dòng cho mỗi việc, nổi lại ở mỗi mốc
và nói đã chờ bao nhiêu ngày. Đây mới là vế "biết việc của mình đang ở đâu", và nó tồn tại để câu trả
lời không phải là một tin nhắn hỏi thăm. Gộp hai phía vào một loại là bắt một bên đọc câu viết cho
bên kia.

**Quá hạn cũng phải nhìn thấy được ở chỗ người ta quyết, không chỉ ở chuông.** Thẻ trong hộp
chờ duyệt mang số ngày đã chờ, và mang nó **từ ngày đầu chứ không từ mốc đầu**: một cái ngưỡng
ở phía vẽ là bản sao thứ hai của các mốc trên kia, mà §4.9 cấm đúng chuyện đó — bản sao sẽ
lệch, và lệch ở đây nghĩa là cái thẻ nói một đằng còn cái chuông nói một nẻo. Con số tự nó đủ
to dần; không cần ai gác cửa cho nó. Nhãn có chữ chứ không chỉ có màu, đúng §9.12 luật 2.

### 9.18 Mười hai việc HR thật sự cần

**1. Hợp đồng sắp hết hạn.** Bỏ lỡ hạn tái ký thì hợp đồng xác định thời hạn **tự thành không
xác định thời hạn** theo luật — một hậu quả pháp lý vĩnh viễn sinh ra từ một ô lịch không ai
nhìn. Cần nhắc theo mốc 30 / 15 / 7 ngày, và danh sách phải mở được từ trang chủ.

**Người được nhắc là bàn nhân sự, vì bàn ấy mới ký được hợp đồng mới.** Còn 30 ngày thì một việc
`CONTRACT_DUE` mở cho `ADMIN` và `HR`, nổi lại ở 15 và 7 ngày, và ở mốc 7 thì thành cảnh báo
(§9.21.4). Nó tự đóng khi sự thật đổi: người ấy có một hợp đồng mới đang hiệu lực, hợp đồng này
thôi hiệu lực, hay người ấy đã nghỉ việc. Một lịch nghỉ mới ghi chưa đóng việc, vì lịch ấy còn huỷ
được, và huỷ rồi thì hợp đồng vẫn hết hạn đúng ngày cũ. Quyết định để hết hạn mà không ký tiếp cũng là
một quyết định, nên HR đóng tay được kèm ghi chú, và lần đóng ấy có dòng audit. Người ký cũng có tin
riêng, nhưng tin ấy tắt mặc định cho tới khi trang của họ có chỗ nói về hợp đồng: báo một điều mà
bấm vào không thấy gì là một ngõ cụt (§9.15 luật 1).

**2. Thử việc sắp kết thúc.** Cùng loại rủi ro: hết thử việc mà không quyết là mặc nhiên nhận
chính thức. Còn 7 ngày thì một việc `PROBATION_DUE` mở cho bàn nhân sự **và quản lý trực tiếp** —
người biết người mới có qua được thử việc hay không là quản lý, còn người ký hợp đồng chính thức là
bàn nhân sự — rồi nổi lại ở 3 và 1 ngày. Bản của quản lý mở hồ sơ, không mở hợp đồng, vì quản lý
không đọc hợp đồng của cấp dưới (§9.4). Việc đóng khi hợp đồng chính thức bắt đầu, khi người ấy đã
nghỉ việc (không phải lúc mới ghi lịch nghỉ), hay khi bàn nhân sự đóng tay kèm ghi chú.

**3. Bảng ngoại lệ của hôm nay.** Không phải "ai đi làm" — mà **ai lệch**: chưa quẹt, quẹt muộn,
quẹt một lần rồi biến mất, nghỉ không đơn, và lượt quẹt mang giờ nghi vấn (§9.8). Danh sách ngắn mà hành động được, mở mỗi sáng.

**4. Danh sách kiểm trước khi chốt lương.** Trước khi `LOCKED` (§9.6), hệ phải tự liệt kê cái
gì còn treo: đơn nghỉ chưa duyệt, giải trình chưa xử, ngày công thiếu, người chưa có mức lương
hiệu lực, người chưa có trong lượt thường nào đã xong, người đã nhận phiếu tháng này ở pháp nhân
khác (§9.6), và **mức lương bắt đầu có hiệu lực trong kỳ** — mức đầu tiên của người mới lẫn mọi lần
tăng. Mục cuối không phải lỗi mà là chỗ hai bàn gặp nhau: nhân sự ghi lương, bàn lương chạy lương
(§9.4), và một lần tăng lương bàn lương không nhìn thấy là một lần tăng không ai đối chiếu. **Chốt
kỳ khi còn mục treo phải cần xác nhận có ghi tên người xác nhận, và ghi lý do.** Chốt đè mục treo mà
để trống ghi chú trả `LOCK_NOTE_REQUIRED`: tên người chỉ nói ai cho qua, lý do mới nói vì sao một
mục còn mở vẫn được cho qua — điều người đọc nhật ký sau này cần để biết lần chốt ấy có chủ ý hay
không.

**5. Nhập hàng loạt từ Excel.** Ba mươi nghìn người không gõ tay được, và dữ liệu đầu vào luôn
bẩn. Nên nhập theo hai nhịp: **chạy thử ra báo cáo lỗi từng dòng**, rồi mới nhập thật. Nhập
thẳng rồi sửa sau là cách chắc chắn nhất để có dữ liệu rác vĩnh viễn.

**6. Điều chỉnh lương hàng loạt.** Tăng lương cả công ty hay cả một phòng là việc một lần một
năm nhưng bắt buộc. "Một phòng" là **cả nhánh** dưới nó, như mọi bộ lọc phòng ban (§9.4). Sinh ra **một loạt dòng `CompensationRecord` mới cùng ngày hiệu lực**
(§9.6), xem trước được trước khi ghi.

**Lương đóng bảo hiểm của mỗi người đi theo chính nó, không theo lương cơ bản.** Ở rất nhiều nơi
hai con số ấy khác nhau (§9.6), nên dòng mới của một người **giữ nguyên lương đóng bảo hiểm** của
dòng đang hiệu lực với người ấy vào ngày tăng, trừ khi người tăng bật `raiseInsuranceSalary`. Bật
rồi thì mức đóng tăng **đúng bước của lương cơ bản**: cùng tỷ lệ, hoặc cùng số tiền cộng thêm,
tính trên mức đóng của chính người ấy. Bản xem trước mang cả hai cặp số của từng người — lương cơ
bản và lương đóng bảo hiểm, đang hưởng và sau khi tăng — nên thứ được xem trước là đúng thứ sẽ được
ghi.

**7. Tái cơ cấu tổ chức.** Chuyển cả một phòng sang cấp trên khác, gộp hai phòng, đổi người quản
lý hàng loạt. Phải xem trước ai bị ảnh hưởng, vì đổi `managerId` là đổi luôn ai duyệt đơn của
họ và ai nhìn thấy dữ liệu của họ (§9.4).

**8. Lương chốt cuối khi nghỉ việc.** Trợ cấp thôi việc, phép năm chưa dùng quy ra tiền, thu hồi
tạm ứng, đối trừ tài sản chưa trả. Đây là phép tính khác hẳn lương tháng và làm tay thì sai.

**Trước khi nói tới chốt cuối, phải trả xong lương tháng cuối.** Một lượt chạy thường lọc
`active = true`, mà hồ sơ đóng tắt cờ ấy ngay sau ngày cuối (§9.14). Người nghỉ ngày 20 thì tới ngày chạy
lương đã `active = false`, **rơi khỏi lượt chạy, và hai mươi ngày công của họ biến mất không để
lại dấu vết nào** — không lỗi, không mục trong danh sách kiểm, chỉ là một cái tên vắng mặt giữa
năm nghìn cái tên. Điều kiện đúng không phải "còn làm việc" mà **"chưa nghỉ trước khi kỳ này
bắt đầu"**: `active = true OR leaveDate >= startDate`. Người nghỉ từ kỳ trước vẫn bị loại, người
nghỉ giữa kỳ này vẫn được tính đủ những ngày họ đã làm.

**Chốt cuối là một lượt chạy riêng trên cùng kỳ**, kiểu `FINAL_SETTLEMENT`, đứng **cạnh** phiếu
thường chứ không thay nó — cùng lý do §9.18 mục 9 để lượt thưởng đứng riêng. Phiếu thường trả
công những ngày đã làm; phiếu chốt cuối trả những thứ chỉ phát sinh **vì** người ta đi.

| Thành phần | Nguồn | Chiều | Nằm ở phiếu nào |
|---|---|---|---|
| Phép năm chưa dùng quy ra tiền | `LeaveBalance` của năm nghỉ, phần còn lại × lương ngày | cộng | chốt cuối |
| Trợ cấp thôi việc | **người nhập**, hệ tính sẵn thâm niên và nửa tháng lương để đối chiếu | cộng | chốt cuối |
| Đối trừ tài sản chưa trả | **người nhập**, hệ liệt kê sẵn tài sản còn cầm | trừ | chốt cuối |
| Thu hồi tạm ứng chưa trả | `SalaryAdvance` ở `PAID` | trừ | **phiếu thường** |

**Tạm ứng không có dòng riêng ở phiếu chốt cuối, và đó là điều đúng.** Lượt chạy thường đã khấu
trừ mọi tạm ứng còn treo của mọi người, mỗi kỳ, từ lúc `SalaryAdvance` ra đời; lúc chốt kỳ thì
chúng chuyển sang `SETTLED` kèm id phiếu đã trừ. Thêm một dòng nữa ở phiếu chốt cuối là **thu
hai lần cùng một khoản**. Với người nghỉ, việc thu hồi không
cần một dòng riêng mà cần đúng bộ lọc ở trên: chỉ lọc `active = true` thì người nghỉ giữa kỳ
không có phiếu thường nào, nên không có chỗ nào trừ; bộ lọc gồm người nghỉ trong kỳ là gồm
luôn việc thu hồi.

**Hai trong bốn là người nhập, và đó là chủ ý chứ không phải chỗ làm dở.** Trợ cấp thôi việc
theo BLLĐ 2019 điều 46 là nửa tháng lương mỗi năm làm việc **trừ đi thời gian đã đóng bảo hiểm
thất nghiệp** — mà hệ này không giữ lịch sử đóng BHTN, nên mọi con số nó tự suy ra đều là bịa
đặt có định dạng đẹp. Tài sản thì `Asset` cố ý **không có cột giá trị**: giá một cái laptop hai
năm tuổi là một cuộc thương lượng, không phải một phép tra bảng. Cái hệ làm được, và phải làm,
là **đặt sẵn mọi thứ cần để người ký nhìn thấy**: số năm làm việc tính tới ngày nghỉ, nửa tháng
lương hiện hành, và danh sách tài sản chưa trả kèm mã. Tự suy ra một con số pháp lý từ dữ liệu
không đủ thì tệ hơn hẳn việc hỏi một câu.

**Trợ cấp mặc định miễn thuế, phép quy ra tiền thì không.** Thông tư 111/2013 miễn thuế cho
trợ cấp thôi việc **trong mức luật định**; phần vượt mức thì chịu thuế. Nên `SettlementItem`
mang cờ `taxable`, mặc định **tắt** cho trợ cấp và **bật** cho mọi thứ khác — phần vượt mức khai
thành một dòng thứ hai có bật cờ, chứ không sửa cờ của dòng đầu. Tiền phép chưa dùng là thu nhập
từ tiền lương, luôn chịu thuế.

**Thuế của lượt chốt cuối tính đúng như lượt thưởng**: phần tăng thêm trên nền kỳ, không tính
lại từ đầu (công thức ở mục 9). Cùng một lý do, và quan trọng hơn là **cùng một đường mã** — hai
công thức thuế trong một hệ thì sớm muộn chúng lệch nhau.

**Chốt cuối cần phiếu thường của cùng kỳ làm nền, y như lượt thưởng.** Không có nền thì không có
thu nhập tính thuế để cộng thêm vào, và một phiếu chốt cuối tính thuế độc lập sẽ rơi vào bậc
thấp nhất. Đây cũng là lý do luật "trả xong lương tháng cuối" ở trên **chặn** luật này: sửa bộ
lọc của lượt chạy thường không phải việc dọn dẹp bên lề, nó là điều kiện để lượt chốt cuối tồn
tại được. Nền đổi thì lượt chốt cuối đã xong quay về nháp, y như lượt thưởng (§9.6).

**Tiền thực nhận âm được, và không được làm tròn lên số không.** Một người tạm ứng mười triệu
rồi nghỉ có thể còn nợ công ty. `Payslip_net_within_gross` đã cố ý thả `netPay` xuống dưới không
vì đúng chuyện này. Một phiếu ép về không là một khoản nợ bị xoá bằng cách không ghi nó.

**9. Thưởng chạy tách khỏi lương tháng.** Thưởng tết, thưởng hiệu quả. Là **lượt chạy riêng trên
cùng kỳ**, vì thuế của khoản thưởng tính cùng kỳ chi trả nhưng nguồn và người duyệt thì khác.

**Thuế của lượt thưởng là phần thuế tăng thêm, không phải thuế tính lại từ đầu.** Thuế TNCN luỹ
tiến trên **tổng thu nhập của kỳ**, nên một phiếu thưởng tính thuế độc lập sẽ rơi vào bậc thấp
và thu thiếu; còn tính lại cả kỳ rồi phát phiếu thứ hai thì trả lương hai lần. Công thức đúng
là hiệu:

```
thuế thưởng = thuế(thu nhập tính thuế kỳ + thưởng) − thuế(thu nhập tính thuế kỳ)
```

Nên lượt thưởng **bắt buộc chạy sau lượt lương tháng của cùng kỳ** và đọc phiếu thường của người
đó làm nền. Không có phiếu nền thì từ chối, chứ không lặng lẽ coi nền bằng không. Lượt thường chạy
lại sau đó là nền đổi: lượt thưởng đã xong quay về nháp và phải chạy lại trước khi chốt (§9.6).

**Thưởng không vào nền đóng bảo hiểm.** Nền đóng là mức lương theo hợp đồng cộng phụ cấp có
tính chất lương, và một khoản thưởng một lần không phải thứ đó — nên phiếu thưởng không có dòng
bảo hiểm nào, cả phía người lao động lẫn phía công ty.

**10. Tạm ứng lương.** Đơn, duyệt, chi, rồi **tự khấu trừ ở kỳ sau**. Không có đường này thì nó
vẫn xảy ra, chỉ là xảy ra ngoài hệ thống.

**11. Ai đang giữ tài sản gì.** Mỗi lần cấp và thu là một dòng chuyển giao (§9.16), và danh sách
"chưa trả" phải nối được vào offboarding.

**12. Số liệu nộp cho cơ quan nhà nước.** Xem §9.19.

### 9.19 Nghĩa vụ pháp lý ở Việt Nam

Ba nhóm, và nhóm thứ ba là nhóm hệ này **bắt buộc** phải làm vì bản chất của nó.

**Báo cáo lao động và bảo hiểm.** Mẫu **D02-LT** — báo cáo tình hình sử dụng lao động kèm danh
sách tham gia BHXH, BHYT, BHTN — nộp **hai lần một năm**, trước ngày 5 tháng 6 và trước ngày 5
tháng 12, theo Quyết định 1040/QĐ-BHXH sửa bởi 948/QĐ-BHXH. Nó cần đúng những trường hệ này đã
giữ: họ tên, mã BHXH, ngày sinh, giới tính, số giấy tờ tuỳ thân, chức danh, loại hợp đồng và
thời hạn, mức lương cùng phụ cấp. **Nên nó phải xuất được, không phải chép tay.** Hợp đồng in vào
D02-LT là hợp đồng hiệu lực ngày chốt; một hợp đồng đã chấm dứt (`TERMINATED`) không mang ngày chấm
dứt, nên với người có `leaveDate` nó được tính còn hiệu lực tới đúng ngày ấy, còn với người chưa có
`leaveDate` thì không tính. Ngoài ra là báo tăng, báo giảm, báo điều chỉnh khi có người vào, ra hoặc
đổi lương. Báo giảm vì không làm việc (`UNPAID_14`) đếm từng tháng theo đúng luật 14 ngày mà phiếu
lương dùng (§9.7), kể cả ngày làm việc trước `hireDate` hay sau `leaveDate`, và mang ngày cuối của
tháng ấy: 8 ngày tháng Tám cộng 7 ngày tháng Chín là hai tháng vẫn đóng, không phải một lần báo giảm.

**Thuế thu nhập cá nhân.** Khấu trừ và kê khai theo kỳ, và **quyết toán năm** cho từng người.
Dữ liệu đã nằm ở `PayslipLine` (§9.6) nếu từng khoản là một dòng — đây là lý do thứ hai để
không nhét phiếu lương vào một ô JSON.

**Bảo vệ dữ liệu cá nhân — và chỗ này hệ chấm công khuôn mặt không có đường vòng.** Nghị định
**13/2023/NĐ-CP**, hiệu lực 01/07/2023, xếp **dữ liệu sinh trắc học, gồm đặc điểm khuôn mặt,
vào nhóm dữ liệu cá nhân nhạy cảm**. Hệ này lưu embedding khuôn mặt trên kiosk và bản mã hoá ở
server, nên nó **là** bên xử lý dữ liệu nhạy cảm, không phải một phần mềm quản lý thông thường.
Bốn nghĩa vụ kéo theo, và cả bốn đều là việc phải dựng chứ không phải điều khoản để dán vào
hợp đồng:

- **Đồng ý riêng cho dữ liệu sinh trắc**, tách khỏi hợp đồng lao động, ghi lại thời điểm và
  phiên bản văn bản đã đồng ý (§9.16 mục tài liệu). Đồng ý gộp vào hợp đồng là đồng ý không
  chứng minh được. **Phép ghi đồng ý nằm ngay cạnh phép gán kiosk mà nó chặn**, trên tab thông
  tin của hồ sơ nhân viên: `POST /enrollments` từ chối bằng `BIOMETRIC_CONSENT_MISSING` khi chưa
  có đồng ý còn hiệu lực, nên một màn hình ghi danh không có chỗ ghi đồng ý là một nút **không
  bao giờ bấm thành công** — và câu lỗi nó trả về không nói được người dùng phải đi đâu để sửa.
  Rút lại cũng ở đó, vì rút lại xoá mẫu trên mọi kiosk và người bấm cần thấy hậu quả ấy viết ra
  cạnh cái nút.
- **Đánh giá tác động xử lý dữ liệu** theo Điều 24, và khai bộ phận phụ trách với Bộ Công an.
- **Nhật ký truy cập**: ai đã xem hoặc xuất dữ liệu sinh trắc, lúc nào. `AuditLog` đã có, phải
  phủ tới đây.
- **Quyền xoá**. Hồ sơ của người nghỉ việc đóng thì mẫu khuôn mặt **xoá thật** ở cả server lẫn
  mọi kiosk từng nhận — hồ sơ nhân sự ở lại, sinh trắc thì không (§9.14). Đây là thứ duy nhất trong hệ bị
  xoá thật, và §7.5 đã có đường `DELETE` xuống kiosk để làm việc đó. Bộ mẫu của một model nhận diện
  mà không còn kiosk đã duyệt nào chạy cũng bị xoá thật ở lượt dọn đêm: không máy nào dùng được nó
  nữa, nên giữ lại chỉ là giữ dữ liệu nhạy cảm vô ích.

### 9.20 Sáu thứ cắt ngang mọi phân hệ

Không thuộc phân hệ nào, nhưng thiếu thì phân hệ nào cũng khó dùng.

**Nhập và xuất hàng loạt.** Mọi bảng lớn cần nhập từ Excel theo hai nhịp — chạy thử, xem báo cáo
lỗi từng dòng, rồi nhập thật — và xuất ra định dạng mở được bằng Excel (kèm BOM, cùng lý do đã
gặp ở bảng chấm công). Năm luật đi kèm:

1. **Danh bạ đi bằng `.xlsx` thật, và vẫn nhận `.csv`.** Server đọc và ghi bằng `exceljs`; hai
   định dạng cho cùng một kết quả. Một file quá 16 MB hay quá 30.000 dòng (`IMPORT_MAX_ROWS`) bị
   từ chối trước khi mở. Việc đọc thân request đi trước mọi guard, nên trần 16 MB chỉ mở cho một
   `POST` mang vé access ký đúng của vai được nhập (ADMIN, HR), còn hạn hoặc hết hạn chưa quá một
   đời vé: vé vừa hết hạn vẫn phải tới được guard để nhận 401 và đổi vé, thay vì nhận một câu
   "file quá lớn" sai. Vé của vai khác hay vé đã chết lâu gặp trần mặc định, nên không bắt được
   máy chủ đọc 16 MB. `.xlsx` là một file nén, và cỡ ghi trong file nén là thứ người gửi tự
   khai, nên server giải nén thật từng phần dưới trần 128 MB trước khi trao file cho bộ đọc: đo
   ngày 25/09, ba mươi nghìn dòng điền đủ mọi cột nén còn 4 MB và bung ra 36 MB. File xuất là
   file nhập: xuất ra rồi nhập lại **không đổi gì**. Lượt chạy thử đếm riêng những dòng không đổi,
   và chỉ người có gì thật sự đổi mới được ghi và có dòng audit (§9.24).
2. **File mẫu sinh lúc tải, từ danh mục của lúc ấy.** Trang tính `employees` mang đúng tên cột
   lượt nhập đọc; pháp nhân, phòng ban, chức danh, ca và kiosk đang dùng thành ô chọn, trỏ vào
   trang tính `catalogues` đi kèm. Quản trị viên vừa thêm một phòng ban thì lần tải sau đã có nó;
   một mẫu tải từ tuần trước mà ghi một phòng ban đã ngừng dùng thì bị lượt chạy thử bắt, không
   lọt vào lúc ghi — trừ khi người ấy vốn đang ở phòng ban đó, vì giữ nguyên không phải là chọn
   lại. Ô chọn ghi `mã · tên`, và lúc nhập chỉ đọc phần mã. Mã phòng ban chỉ duy nhất trong một
   pháp nhân, nên khi công ty có hơn một pháp nhân ô chọn phòng ban ghi `mã · tên · mã pháp nhân`,
   và phần cuối ấy phải khớp pháp nhân của dòng.
3. **Một dòng làm được trọn việc của một người mới:** hồ sơ, ca từ một ngày (`shiftName`,
   `shiftFrom`, mặc định là ngày vào làm, không có thì hôm nay), đồng ý dữ liệu khuôn mặt bản giấy
   (`consentPaper`), kiosk sẽ lấy mặt (`kioskId`), và mở đăng nhập kèm thư mời (`openLogin`). Bốn
   việc sau đi qua đúng luật của việc lẻ và chỉ làm phần còn thiếu: ca chỉ thêm khi đúng lượt xếp
   ấy chưa có; kiosk chỉ gán khi cặp máy–người chưa có, không bao giờ gán lại một cặp đang giữ mặt,
   vì gán lại là đẩy nó sang `RETAKE`; đăng nhập chỉ mở cho người chưa có. `consentPaper` là `YES`
   thì người chưa có đồng ý còn hiệu lực được ghi một đồng ý cách `PAPER`, đúng như nút trên hồ sơ
   ghi: văn bản là bản máy chủ đang phát, người bấm nhập đứng tên, mỗi người một dòng audit
   `biometric.consent.grant`. Nó ghi **trong** giao dịch của lượt nhập, nên `kioskId` của chính dòng
   ấy gán được ngay trong cùng lượt; kiosk chỉ còn là cảnh báo khi người ấy vừa không có đồng ý vừa
   không ghi `YES`. `NO` hay ô trống không bao giờ rút một đồng ý — rút là việc của hồ sơ, nơi hậu quả
   xoá mẫu được viết ra cạnh nút (§9.19). File xuất ghi `YES` cho người đang có đồng ý, nên xuất rồi
   nhập lại vẫn không đổi gì. Thư và tin xuống kiosk đi sau khi giao dịch commit; một lô gán kiosk
   đẩy số hiệu danh sách lên một lần và gửi mỗi người một tin với số liền nhau (§7.5).
4. **Ô trống là giữ nguyên, `-` là xoá, và lượt chạy thử nói đúng những gì nút nhập sẽ làm.** Với
   người đã có hồ sơ, một ô để trống không đổi gì, và một ô chỉ có `-` xoá trường ấy: điện thoại,
   ngày sinh, giới tính, ba số giấy tờ, ngày vào làm, phòng ban, chức danh và người quản lý. Mã và
   họ tên không bao giờ xoá; pháp nhân, lương, ca, kiosk, đồng ý và đăng nhập cũng không, vì mỗi thứ
   ấy có đường riêng để gỡ, nên một `-` ở đó là lỗi. Với người mới, `-` cũng chỉ là ô trống. Lượt
   chạy thử liệt kê, cho từng người sẽ đổi, những trường được ghi giá trị mới và những trường bị xoá
   (một trăm người đầu, số còn lại đếm), tách lỗi khỏi cảnh báo — lỗi chặn nút nhập, cảnh báo thì
   không — và cả hai kèm dòng, cột. Email cá nhân và tài khoản ngân hàng của người đã có hồ sơ chỉ
   đổi bằng đơn (§9.17 luật 1 và 3), nên dòng định đổi chúng là cảnh báo thay vì im lặng giữ giá
   trị cũ. Kiosk cho người chưa đồng ý, mở đăng nhập cho người không có email hay có email đã thuộc
   tài khoản khác, và việc thêm — kể cả ghi đồng ý — cho người đã nghỉ cũng là cảnh báo: phần hồ sơ
   vẫn ghi, việc ấy thì bỏ qua.
5. **Không ô nào thành công thức.** Ô bắt đầu bằng `=` `+` `-` `@`, tab hay CR được viết thành
   chữ, ở mọi file xuất, kể cả file dựng ngay trong trình duyệt (§7.2) và file trả ngân hàng:
   `.xlsx` ghi ô chuỗi, `.csv` thêm `'` đằng trước. Ba ô đi thẳng vào file ngân hàng còn bị chặn
   từ cửa vào, ở mọi đường ghi chúng — tạo hồ sơ, đơn đổi hồ sơ, nhập file: số tài khoản chỉ gồm
   chữ và số, dài 4 tới 34 ký tự (34 là độ dài của IBAN dài nhất); tên ngân hàng và họ tên không
   mở đầu bằng `=` `+` `-` `@` và không chứa xuống dòng. Lượt nhập chỉ xét giá trị nó sẽ ghi, nên
   một hồ sơ cũ mang giá trị trái luật vẫn xuất ra rồi nhập lại không lỗi. Chặn ở cửa vào vì file
   ngân hàng còn đi tiếp sang phần mềm của ngân hàng, nơi dấu `'` không còn che chở được.

**Thao tác trên nhiều người.** Danh bạ chọn được nhiều dòng, hoặc chọn **cả N người khớp bộ lọc**
khi bảng mới tải một phần; lúc ấy trình duyệt gửi bộ lọc, không gửi N mã, và server tự giải bộ
lọc trong phạm vi người xem (§9.4). Thanh chọn làm được năm việc: đổi chức danh, phòng ban, cấp
quản lý hay pháp nhân; mở đăng nhập và gửi thư mời, hoặc gửi lại cho người chưa đặt mật khẩu; gán
vào một kiosk; xếp vào một ca; cho nghỉ việc với một ngày làm việc cuối chung (§9.14). Mọi việc
hàng loạt theo cùng một khuôn:

- **Xem trước rồi mới ghi**, như tái cơ cấu (§9.18 mục 7): ai đổi, đổi gì, ai bị bỏ qua.
- **Mỗi dòng đi qua đúng luật của việc lẻ**, và người không làm được thì vào danh sách bỏ qua
  kèm mã lý do: đã nghỉ, đã có lịch nghỉ, không có email, đã có đăng nhập, chưa đồng ý dữ liệu
  khuôn mặt, phòng ban thuộc pháp nhân khác, là chính người bấm.
- **Việc không đảo ngược được thì hỏi lại bằng đúng số người và hậu quả.** Cho nghỉ việc nói "N
  người, đăng nhập khoá và mặt bị xoá trên mọi kiosk từ ngày …", nút đỏ, và nút chỉ bấm được sau
  khi đã xem trước.
- **Một giao dịch cho phần ghi, thư và tin xuống kiosk đi sau commit.** Một lô gán kiosk đẩy số
  hiệu danh sách lên một lần cho cả lô và gửi mỗi người một tin với số liền nhau (§7.5).
- **Một dòng audit cho mỗi người**, như khi sửa lẻ (§9.24). Một lô tối đa 5.000 người.

**Lọc ra đúng nhóm cần làm, rồi mới chọn cả nhóm.** Danh sách bỏ qua là lưới an toàn, không phải
cách làm việc: người dùng không phải chọn cả phòng rồi đọc xem ai bị bỏ qua. Danh bạ có ba bộ lọc
khớp bốn việc đầu trên thanh chọn, mỗi lựa chọn mang số người khớp (§9.12); cho nghỉ việc lọc bằng
phòng ban và trạng thái *đang làm* sẵn có:

| Bộ lọc | Lựa chọn | Cho việc |
|---|---|---|
| Tài khoản | chưa có · đã mời, chưa đặt mật khẩu · đang dùng · bị khoá | mời đăng nhập, gửi lại liên kết |
| Khuôn mặt | chưa gán kiosk nào · chờ lấy mặt · đã có mặt · chưa đồng ý dữ liệu khuôn mặt · thiếu email cá nhân | gán kiosk, ghi đồng ý, bổ sung email |
| Ca làm | chưa xếp ca · đã có ca, tính theo hôm nay của công ty (§9.8) | xếp ca |

Các bộ lọc ấy là điều kiện của chính truy vấn danh bạ, nên "chọn cả N người khớp bộ lọc" gửi đúng
điều kiện ấy và server giải ra đúng tập người đang thấy.

**Trung tâm thông báo.** Chuông trên thanh trên cho việc của hôm nay, trang `Thông báo` cho mọi thứ
còn lại — tìm theo tên hay mã người, lọc theo nhóm và ngày, đánh dấu nhiều dòng một lúc — và thư cho
thứ phải rời khỏi ứng dụng. Mỗi người tự chọn nhận gì, trong đúng những loại vai ấy nhận. Không có nó
thì hoặc gửi quá nhiều rồi bị bỏ qua, hoặc gửi quá ít rồi đơn nằm chết. Toàn bộ luật ở §9.21.4: tin
khác việc ở đâu, ai nhận, ai đã xử lý thì mọi người nhận thấy thế nào, giữ bao lâu.

**Uỷ quyền duyệt.** Cấp trên nghỉ phép thì đơn của cấp dưới không được đứng lại. Uỷ quyền có
thời hạn, và **việc đã duyệt ghi tên người duyệt thật**, không ghi tên người uỷ quyền. Đơn ghi quản
lý trực tiếp làm người duyệt; người đứng thay tính theo hôm nay và phải có vai mở được hộp chờ duyệt
(§9.21.4).

**Nhiều pháp nhân.** Ở quy mô này công ty thường có nhiều chi nhánh hoặc nhiều pháp nhân, mà
lương và báo cáo BHXH nộp **theo từng pháp nhân**. Nên `LegalEntity` phải có từ đầu và mọi bảng
lương gắn vào nó — thêm vào sau là sửa mọi truy vấn.

**Điện thoại là thiết bị chính của người lao động, không phải máy tính.** Công nhân không có
máy để mở cổng nhân viên. Bốn màn của §9.10 dành cho `EMPLOYEE` phải dùng được trên màn hình
hẹp; phần quản trị thì không cần.

**Tìm kiếm toàn cục.** Ở ba mươi nghìn hồ sơ, điều hướng bằng menu là quá chậm cho việc HR làm
nhiều nhất trong ngày: tìm một người. Một ô (`/` hoặc Ctrl K) tìm ra mọi thứ người dùng mở được, gập
dấu theo §9.9 luật 4, gợi ý ngay từ chữ đang gõ kể cả khi bộ gõ chưa chốt từ:

| Loại | Khớp theo | Ai thấy (§9.4) |
|---|---|---|
| Trang | tên trang theo ngôn ngữ đang dùng | trang vai ấy mở được |
| Người | tên, mã | phạm vi nhân viên của vai |
| Phòng ban | tên, mã | ai mở được danh bạ |
| Đơn: nghỉ, tăng ca, giải trình, công tác, làm từ xa | người gửi, lý do, tên loại ("nghỉ phép"), ngày ("23/09", "23/09/2026") | bàn nhân sự; quản lý theo cây; người khác chỉ đơn của mình |
| Giấy xác nhận, sửa thông tin, khiếu nại phiếu lương, người phụ thuộc, tạm ứng | người gửi, tên loại | bàn nhân sự hoặc bàn lương theo loại; người khác chỉ của mình |
| Phiếu lương | người, tháng ("08/2026") | bàn lương hoặc chính mình; không có bản nháp |
| Kỳ lương | tháng ("08/2026", "2026-08") | bàn lương |
| Kiosk | mã, tên, vị trí | ADMIN |
| Tài sản | mã, serial, tên | bàn nhân sự |
| Tài liệu | tiêu đề | ai đọc được tài liệu ấy |

Mỗi dòng mở tới trang mà vai ấy mở được (`lib/nav.ts`), đúng bản ghi ấy chứ không phải danh sách
chung; không có trang nào cho vai ấy thì không trả dòng đó, vì một dòng đá người dùng về trang chủ là
một đường cụt. Mỗi loại tối đa 5 dòng, khớp đầu chữ xếp trước khớp giữa chữ, rồi mới nhất trước; loại
nào còn hơn 5 thì có dòng *Xem tất cả* mở trang danh sách của loại ấy với sẵn từ khoá, vì §9.12 cấm
cắt im lặng.

### 9.21 Điện thoại: thiết bị chính của phần lớn người dùng

Ở một công ty vài nghìn người, **số người có máy tính là thiểu số**. Công nhân, nhân viên kho,
lái xe, bảo vệ — họ chỉ có điện thoại. Nếu cổng nhân viên chỉ dùng được trên máy tính thì mọi
thứ §9.17 hứa đều quay về thành tin nhắn cho HR, và cả phần này thành trang trí.

**PWA, không phải ứng dụng native.** Cài được từ trình duyệt, chạy toàn màn hình, nhận thông
báo đẩy — và **web push nay chạy trên cả iOS**. Native chỉ đáng khi phải chạm sâu vào phần cứng
(BLE, AR, cảm biến chạy nền), mà trong hệ này phần cứng **chính là cái kiosk**, không phải cái
điện thoại. Chọn native ở đây là nhận thêm hai bản dựng, hai vòng duyệt cửa hàng và hai chỗ để
quên vá, đổi lại không được gì.

**Không chấm công bằng điện thoại — và đây là quyết định, không phải thiếu sót.** Phần mềm HR
trong nước hay có chấm công GPS. Hệ này **cố ý không làm**, vì toàn bộ §3 và §6 tồn tại để một
lượt chấm công không giả được: có liveness, có mẫu khuôn mặt, có phần cứng đặt tại chỗ. Thêm
một đường GPS giả được trong ba mươi giây là tự phá đúng thứ mình vừa xây. Điện thoại ở đây để
**xem và gửi đơn**, không để chấm công.

#### 9.21.1 Hai mô hình điều hướng, không phải một cái thu nhỏ

Thanh bên của §9.15 là cấu trúc đúng cho màn rộng và **sai hoàn toàn cho màn hẹp**: nó nuốt
một phần ba bề ngang hoặc trốn sau một nút mà không ai bấm.

| | Màn rộng | Màn hẹp |
|---|---|---|
| Điều hướng chính | thanh bên chia nhóm, gập được | **thanh tab dưới đáy**, tối đa 5 mục |
| Hành động chính | nút trong trang | **neo ở đáy**, trong tầm ngón cái |
| Bảng | nhiều cột, cuộn ngang | **thẻ một dòng một người**, không cuộn ngang |
| Bộ lọc | hàng ngang trên bảng | **tấm trượt lên từ đáy** |

Thanh tab có đúng năm ô: **Trang chủ · Lịch ca · Chấm công · Đơn từ · Lương**. Quá năm thì mục
nào cũng hẹp và chạm nhầm — đó là lý do trần năm, không phải thẩm mỹ.

**Năm ô ấy là cố định, và tính năng tự phục vụ mới đi vào `Trang của tôi` chứ không xin thêm ô.**
Ba lần thêm một đích tới cho người lao động là ba lần thanh tab vỡ, và mỗi lần chữa bằng cách
xếp lại thứ tự thì lần sau lại vỡ tiếp — đó là dấu hiệu cấu trúc, không phải chuyện ưu tiên.
Thanh tab trả lời **câu hỏi người ta mở máy lên để hỏi**, và số câu hỏi ấy không tăng theo số
tính năng. Giấy xác nhận, đăng ký người phụ thuộc, quyết toán thuế — mỗi năm dùng vài lần — là
**thẻ trên trang chủ**, nơi vốn đã là chỗ để liệt kê những thứ làm được.

**Vai bàn giấy đổi ô thứ năm lấy nút "Thêm", và đó là đánh đổi chứ không phải ngoại lệ bỏ quên.**
`HR`, `PAYROLL`, `ADMIN` có mười mấy đích tới, không cách nào nhét vừa năm ô, nên ô cuối thành
cửa vào phần còn lại và `Lương` lùi vào trong. Chấp nhận được vì họ là nhóm **ít dùng điện
thoại nhất** và có thanh bên đầy đủ trên máy tính; người lao động — nhóm chỉ có điện thoại —
giữ nguyên năm ô.

**Hộp chờ duyệt không nằm trong thanh tab, nó nằm trên thanh trên cùng cạnh chuông.** Để nó
làm mục thứ năm của `MANAGER` thì hỏng ngay khi có mục thứ sáu: một người quản lý
cũng là một người lao động, nên nhét *việc của người khác* vào thanh dành cho *việc của mình*
là bắt hai thứ tranh nhau năm ô. Thanh trên cùng hợp hơn vì hộp duyệt **giống cái chuông hơn là
giống một trang**: nó là thứ chờ mình xử lý, có số đếm, và cần **nhìn thấy từ mọi màn** chứ
không chỉ khi đang đứng ở tầng gốc. Đổi lại, số đếm hiện liên tục thay vì biến mất sau một lần
chạm — với vai có nhiều đích tới mức phải có nút "Thêm", nằm trong thanh tab là nó bị chôn hẳn.

Năm mục ấy là **việc của chính mình**, và thứ tự theo câu hỏi người ta mở máy lên để hỏi: hôm
nay thế nào, mai vào ca nào, tháng này đi làm đủ chưa, đơn của tôi tới đâu, tháng rồi lĩnh bao
nhiêu. `Lịch ca` đứng thứ hai vì với người làm ca, đó là câu hỏi mở ứng dụng lên để hỏi.

**Bảng trên màn hẹp không phải là bảng.** Cuộn ngang một bảng bảy cột trên điện thoại là thao
tác không ai làm. Mỗi dòng thành một thẻ mang ba thông tin quan trọng nhất, chạm vào mở chi
tiết. Cột nào không lọt vào ba thứ đó thì nó không quan trọng như mình tưởng.

#### 9.21.2 Vùng ngón cái quyết định chỗ đặt nút

Người ta cầm điện thoại một tay, và **góc trên bên kia của màn hình là chỗ khó với nhất**. Nên:

- Hành động chính nằm **ở đáy**, không ở đầu trang. Nút *Duyệt* và *Từ chối* của một đơn nằm
  dưới cùng thẻ, sau khi đã đọc hết nội dung — vừa đúng tầm tay vừa đúng thứ tự đọc.
- Hành động **phá huỷ không đặt cạnh hành động thường dùng**. Xoá không nằm sát Lưu.
- Điều hướng lùi dùng cả cử chỉ vuốt lẫn nút, vì một nửa số người không biết cử chỉ.

**Mọi đích chạm tối thiểu 44 × 44 px, và cách đạt nó là theo loại con trỏ chứ không theo bề
ngang màn.** Nới cỡ theo breakpoint thì một cái tablet cắm chuột phải chịu nút to vô cớ, còn
một cái điện thoại xoay ngang lại tụt về cỡ chuột. `components/ui/` vì thế khai cỡ cảm ứng dưới
`pointer-coarse`: nút, ô nhập và ô chọn lên **44 px** khi con trỏ là ngón tay và giữ **40 px**
khi là chuột, còn ô tích nhỏ thì bọc trong một nhãn cao 44 px thay vì phóng to chính ô. Đo lại
ngày 20/09: `button`, `input`, `select`, `checkbox` đều đạt trên con trỏ thô.

#### 9.21.3 Mạng yếu là trạng thái thường, không phải lỗi

Nhà xưởng, tầng hầm, ngoài công trường. Ba luật:

1. **Thứ đã xem phải xem lại được khi mất mạng, nhưng chỉ bởi người đã xem.** Phiếu lương gần
   nhất, số dư phép, lịch ca của tôi — service worker giữ bản đã tải trong ngăn của tài khoản tôi
   và xoá khi tôi đăng xuất (§4.7). Một người mở ứng dụng trong hầm gửi xe để xem ca mai phải
   thấy được ca mai.
2. **Đơn gửi lúc mất mạng thì xếp hàng, không mất.** Ghi lại, đồng bộ khi có sóng, và **nói rõ
   là đang chờ gửi** — im lặng ở đây là người ta gửi lại ba lần.

   **Hàng đợi nằm ở trang, không nằm ở Background Sync.** API ấy gọn hơn nhưng Safari trên iOS
   không có, mà iOS chính là lý do §9.21 chọn PWA. Một cơ chế chạy ở mọi nơi hơn hai cơ chế mà
   một cái im lặng trên nửa số máy. Nên: IndexedDB giữ đơn chưa gửi, và ba lúc thử lại — khi
   trình duyệt báo `online`, khi người ta mở lại ứng dụng, và một nhịp chậm trong lúc mở.

   **Mỗi đơn trong hàng mang tài khoản đã xếp nó, và chỉ đi bằng vé của chính tài khoản ấy.**
   Máy dùng chung không được gửi đơn của người trước dưới tên người sau. Đơn của người khác nằm
   chờ tới khi chủ của nó đăng nhập lại. Đăng xuất có chủ đích lúc còn đơn chưa gửi thì hỏi
   trước, và đồng ý thì bỏ các đơn ấy; phiên chỉ rơi vì gia hạn hỏng thì giữ nguyên, vì đó
   thường chỉ là mất sóng.

   **Xếp hàng là giao ít nhất một lần, nên đơn phải mang khoá của chính nó.** Một đơn gửi đi
   rồi mất phản hồi trên đường về là chuyện thường của mạng yếu; lần thử sau không phân biệt
   được nó với một đơn chưa tới. Đây **đúng bài toán §4.3 đã giải cho kiosk** bằng
   `unique(deviceId, localId)`, và cái điện thoại không phải một bài toán khác. Nên `Request`
   mang `clientKey` do máy gửi sinh ra, duy nhất toàn bảng.

   **Khoá trùng trả về đơn đã có, không trả 409.** Đây là chỗ dễ chọn sai: 409 đúng về mặt
   giao thức nhưng biến một lần giao lại thành một lỗi người dùng nhìn thấy, trong khi việc họ
   định làm **đã xong rồi**. Trả lại chính dòng ấy thì lần thử thứ hai và thứ mười đều kết thúc
   ở cùng một chỗ, và hàng đợi xoá mục ấy đi mà không phải đoán.

   **Ràng buộc chống chồng ngày không thay được khoá này.** Nó chỉ phủ `kind = 'LEAVE'` (§9.5),
   nên một đơn tăng ca hay một đơn giải trình công giao lại hai lần sẽ thành hai dòng. Dựa vào
   nó là dựa vào một hàng rào chỉ chắn một trong năm lối.
3. **Tải trang đầu phải nhẹ.** Máy Android tầm thấp trên 3G là cấu hình thật của người dùng
   này, không phải trường hợp biên.

#### 9.21.4 Tin, việc, và ai đã xử lý

Không có thông báo thì một cổng tự phục vụ chỉ được mở khi người ta nhớ ra nó. Nhưng một cái chuông
chỉ biết *đã đọc* và *chưa đọc* hỏng đúng ở chỗ đông người nhất: ba người bàn nhân sự cùng được báo
một đơn, một người duyệt xong, hai người kia vẫn giữ một dòng "có đơn chờ bạn duyệt" chưa đọc, mở ra
thì gặp một câu từ chối. Mục này tách hai thứ mà một bảng thông báo đơn lẻ trộn làm một, nói ai nhận
cái gì, và nói khi việc đã xong thì mọi người nhận biết điều đó bằng cách nào.

**Tin và việc là hai thứ, và chỉ việc có trạng thái chung.**

| | Tin | Việc |
|---|---|---|
| Nói gì | một chuyện đã xảy ra với tôi: đơn của tôi đã được duyệt, phiếu lương đã phát | một việc đang chờ một nhóm: đơn chờ bàn nhân sự, hợp đồng sắp hết hạn, kiosk mất kết nối |
| Lưu ở | một dòng `Notification` mỗi người nhận | **một** dòng `NoticeItem` cho cả nhóm, cộng một dòng `Notification` mỗi người nhận trỏ vào nó |
| Trạng thái | của riêng người đọc: chưa đọc · đã đọc · đã cất | của chính việc: `OPEN` → `DONE` · `WITHDRAWN` · `EXPIRED` · `CLEARED`, kèm kết quả, người làm, lúc xong; dòng của người đã ra khỏi nhóm mang `leftAt` và đọc `MOVED`, còn việc vẫn mở cho người ở lại |

**Đã đọc là *tôi đã thấy*; đã xử lý là *có người đã làm*, và mọi người nhận đều thấy điều đó.** Câu
ấy đứng nguyên văn trên trang thông báo, vì hai trạng thái cùng hiện bằng một dấu chấm mà nghĩa khác
hẳn: đọc là việc của từng người, xử lý là việc của cả nhóm.

**Việc đóng đúng một lần, và mọi người nhận thấy cùng một kết quả.** Khi một người trong nhóm xử lý
việc qua đường nghiệp vụ của nó — duyệt, từ chối, cấp, chi, trả lời:

1. Việc đóng bằng `UPDATE … WHERE state = 'OPEN'` rồi đếm số dòng đã đổi (§9.23 luật 3). Hai người
   bấm cùng lúc thì đúng một người đóng; người kia nhận `409` từ chính đường nghiệp vụ, và tin cho
   người gửi chỉ sinh một lần.
2. Dòng của mọi người nhận đọc *Đã được X duyệt lúc T*, rời tab *Cần xử lý*, và **tính là đã đọc** —
   họ không còn gì phải làm với nó, và một dòng chưa đọc cho việc đã xong là thứ đầu tiên người ta
   học cách lờ đi. Chính người làm thấy *Bạn đã duyệt lúc T*.
3. Một tin realtime tới mọi máy đang mở của mọi người nhận: danh sách trên màn người thứ hai đổi
   ngay, và bảng quyết định họ đang mở thành khối chỉ đọc *Đã được X duyệt lúc T · ghi chú* — không
   để họ bấm vào một đơn không còn chờ rồi đọc một câu từ chối.

**Bảng nghiệp vụ là sự thật; việc chỉ là bóng của nó.** `Request.state`, `SalaryAdvance.state` và các
bảng cùng loại quyết định một việc còn mở hay không; `NoticeItem` chỉ giữ ai được báo, ai đã đọc, ai
đã xử lý. Việc đóng **ngay sau** khi giao dịch nghiệp vụ commit, và lỗi ở bước ấy bị nuốt như mọi lỗi
thông báo (cuối mục). Bù lại có **một lượt đối soát mỗi giờ**, làm hai việc và ghi hai con số theo
từng hàng đợi.

1. Đóng mọi việc mà dòng nghiệp vụ của nó đã xong, với trạng thái, kết quả, người làm và lúc xong đọc
   từ chính dòng ấy; dòng nghiệp vụ không còn thì việc thành `EXPIRED`. Mở việc cho mọi dòng nghiệp vụ
   đang chờ mà chưa có việc, vì bước mở sau commit nuốt lỗi y như bước đóng. Số việc vừa đóng và vừa
   mở **phải bằng 0**. Khác 0 nghĩa là có một đường ghi quên mở hay quên đóng việc: lượt đối soát che
   lỗi ấy khỏi người dùng, nhưng nó là lưới đỡ, không phải cơ chế để đường ghi nào dựa vào.
2. Tính lại nhóm của mọi việc còn mở bằng `audienceOf`, vì nhóm đổi cả khi không đường ghi nào chạm
   vào việc: uỷ quyền bắt đầu hay hết hạn, đăng nhập bị khoá, vai đổi, đơn qua mốc 7 ngày. Người mới
   vào nhóm có một dòng **đã đọc** và không bị đẩy — việc nằm sẵn trong *Cần xử lý* của họ, còn
   tiếng là phần của lượt nhắc theo mốc, chạy giờ hành chính chứ không chạy lúc nửa đêm; người ra
   khỏi nhóm thì dòng ghi `leftAt`. Con số này không phải lỗi.

Đường ghi nào đổi người duyệt — sửa một hồ sơ, chuyển hàng loạt, nhập file, tái cơ cấu — thì không
đợi lượt đối soát: nó tính lại nhóm ngay sau commit, và người mới được báo như lúc đơn vừa gửi.

**Ai nhận việc: đúng những người thấy nó trong hộp chờ duyệt, tính bằng cùng một hàm.** Hộp chờ duyệt
(§9.10, §9.15) đã có bốn vị từ: bàn nào quyết hàng đợi nào (`QUEUE_DESKS`), đơn nào đang chờ người xem
kể cả khi họ đứng thay hôm nay, bàn không thấy việc của chính mình trong hàng đợi mình quyết, và không
ai quyết việc của chính mình (§9.4). `audienceOf` là **một** hàm dựng từ chính bốn vị từ ấy, và hộp lẫn
chuông cùng gọi nó: hộp hỏi *việc nào đang chờ người này*, chuông hỏi *việc này đang chờ những ai*, và
câu thứ hai được trả lời bằng cách hỏi câu thứ nhất cho từng người có thể nằm trong nhóm. Hai phép
tính thì sớm muộn có người được báo mà mở hộp không thấy gì, hoặc thấy việc mà không ai báo. Ba điều
suy ra mà không cần luật riêng: quản lý không bao giờ nhận việc về lương của cấp dưới; người gửi không
bao giờ nằm trong nhóm của việc mình gửi; đơn của người không có quản lý, hay có quản lý mà quản lý ấy
không có đăng nhập đang dùng, về bàn nhân sự (§9.15).

Năm chữ trong đoạn trên có đúng một nghĩa, vì hộp và chuông đọc chung:

- **Người duyệt** là quản lý trực tiếp ghi vào đơn lúc gửi (`Request.approverId`), đổi theo khi người
  ấy đổi quản lý (§9.4); không bao giờ là người đứng thay.
- **Người đứng thay** tính lúc đọc, theo ngày hôm nay của công ty (§9.8), không theo ngày của đơn:
  uỷ quyền bắt đầu thì người đứng thay thấy mọi đơn đang chờ quản lý ấy, hết hạn thì thôi, còn quản
  lý thì thấy suốt. Ai quyết trước thì việc đóng cho cả hai.
- **Đăng nhập đang dùng** là đăng nhập không bị khoá **và** có vai mở được *Chờ duyệt* (`ADMIN`,
  `HR`, `PAYROLL`, `MANAGER` ở bảng trang §9.15). Luật ấy áp cho cả người duyệt lẫn người đứng thay:
  người đứng thay vai `EMPLOYEE` không mở được hộp, không mở được `/leave`, nên không được tính —
  không thấy, không được báo, không quyết. Đường tạo uỷ quyền, khi có, từ chối một người như vậy thay
  vì ghi một uỷ quyền không ai dùng được. Một tài khoản `HR` hay `PAYROLL` chưa gắn hồ sơ của chính mình
  cũng không được tính, vì §9.4 từ chối mọi quyết định của nó (`DESK_NEEDS_EMPLOYEE`).
- **Người gửi** gồm cả người xin hộ: một đổi thông tin bàn nhân sự xin thay cho người khác thì người
  xin không thấy nó trong hộp, không được báo và không quyết (§9.17 mục 6).
- **Mốc 7 ngày** là lượt nhắc 7 ngày: đơn đã chờ đủ 7 ngày theo ngày của công ty mà còn chờ một quản
  lý thì từ lúc ấy nằm cả trong hộp của bàn nhân sự, và bàn được báo ngay trong lượt nhắc ấy.

**Chi tiết về người trong việc dựng lúc đọc, qua phạm vi của người đọc lúc ấy.** Dòng chỉ giữ tham
chiếu. Tên, mã, phòng ban, ngày tháng dựng lúc đọc, qua `visibleEmployeeIds` với dữ liệu nhân sự và
`deskOrSelfEmployeeIds` với lương và giấy tờ (§9.4). Ngoài phạm vi thì dòng vẫn còn nhưng chủ thể
thành `hidden`: không tên, không đường mở. Một người nhân sự bị hạ vai vẫn thấy lịch sử chuông của
mình, nhưng không đọc lại được tên những người họ đã hết quyền thấy — chép tên vào dòng lúc ghi là giữ
lại đúng cái quyền vừa bị thu.

**Việc.** Mỗi việc khoá bằng `key` dạng `<hàng đợi>:<id chủ thể>[:<phần phụ>]`, nên một chủ thể không
bao giờ có hai việc mở trong cùng một hàng đợi. Tên hàng đợi trong khoá viết thường, nối bằng gạch
ngang: `requests:<id đơn>`, `advances-to-pay:<id tạm ứng>`, `disputes:<id khiếu nại>`. Phần phụ tách
những việc độc lập của cùng một chủ thể. Mỗi người ký nhận một phiên bản tài liệu là một việc:
`documents:<id phiên bản>:<id nhân viên>`. Mỗi điều một kiosk báo cũng là một việc:
`kiosk:<id máy>:offline`, `:pending`, `:update`, một khoá cho từng mã lỗi viết thường nối gạch ngang
như `:camera-fault`, và hai loạt `:spoof`, `:unknown`. Một bản phát hành chờ cả đội lên là
`releases:<id bản>`, và một người phải lấy mặt lại là `recapture:<id nhân viên>`.

**Việc của một tình trạng lặp lại mở lại được dưới đúng khoá cũ.** Kiosk tuần này mất kết nối, tuần
sau mất lại; một lỗi phần cứng đã đóng, vì máy đã chạy lại hay vì `ADMIN` đóng tay, rồi tái phát; sao
lưu hỏng hai lần trong một ngày; một người lấy mặt lại xong thì lần đổi model nhận diện sau lại phải lấy
nữa. Lần mở sau thấy khoá đã đóng thì việc cũ cùng các dòng của nó chuyển sang khoá
`<khoá>:<lúc đóng, mili giây>`, giữ nguyên ai đã xử lý và lúc nào, rồi việc mới mở dưới khoá cũ. Ba
hàng đợi `KIOSK`, `BACKUP` và `RECAPTURE` làm vậy, và `DOCUMENTS` trong đúng một trường hợp: việc ký đã
`EXPIRED` vì tài liệu ngừng dùng hay người ấy rời đối tượng, rồi tài liệu dùng lại hay người ấy vào lại
đối tượng khi phiên bản ấy vẫn mới nhất và người ấy chưa ký. Đơn từ, hợp đồng, bản phát hành và mọi
việc mà mỗi lần có một chủ thể riêng thì đã đóng là đóng hẳn, và một lượt quét chạy lại không mở lại
được chúng.

| `kind` · hàng đợi | Mở khi | Tới ai | Nhắc | Đóng khi | Mở trang |
|---|---|---|---|---|---|
| `REQUEST_WAITING` · `REQUESTS` (năm loại đơn) | gửi đơn | người duyệt và người đứng thay hôm nay; không có quản lý, hay quản lý không có đăng nhập đang dùng → bàn nhân sự | 3 · 7 · 14 ngày; ở mốc 7, đơn đang chờ một quản lý thì bàn nhân sự vào nhóm | quyết → `DONE`; người gửi rút → `WITHDRAWN`; đổi người duyệt → dòng của người cũ thành `MOVED`, dòng mới cho người mới, việc vẫn mở | `/leave/<id>` |
| `REQUEST_WAITING` · `ADVANCES_TO_DECIDE` | gửi đơn tạm ứng | `ADMIN`, `HR`; không bao giờ quản lý | 3 · 7 | quyết; rút | `/approvals?tab=advancesToDecide&open=<id>` |
| `REQUEST_WAITING` · `ADVANCES_TO_PAY` | tạm ứng được duyệt | `ADMIN`, `PAYROLL` | 3 · 7 | đã chi | `/approvals?tab=advancesToPay&open=<id>` |
| `REQUEST_WAITING` · `CERTIFICATES` | xin giấy xác nhận | `ADMIN`, `HR`, `PAYROLL` | 3 · 7 | cấp; từ chối; rút | `/approvals?tab=certificates&open=<id>` |
| `REQUEST_WAITING` · `PROFILE_CHANGES` | xin đổi thông tin | `ADMIN`, `HR` | 3 · 7 | duyệt; từ chối; rút | `/approvals?tab=profileChanges&open=<id>` |
| `REQUEST_WAITING` · `DISPUTES` | khiếu nại phiếu lương — khoá theo id khiếu nại, không theo phiếu | `ADMIN`, `PAYROLL` | một ngày trước hạn trả lời; quá hạn thì `WARNING` | trả lời; rút | `/approvals?tab=disputes&open=<id>` |
| `REQUEST_WAITING` · `DEPENDENTS` | đăng ký người phụ thuộc | `ADMIN`, `PAYROLL` | 3 · 7 | quyết | `/approvals?tab=dependents&open=<id>` |
| `CONTRACT_DUE` · `CONTRACTS_DUE` | hợp đồng có hạn còn ≤ 30 ngày | `ADMIN`, `HR` | 15 · 7, `WARNING` ở 7 | có hợp đồng mới `ACTIVE`; hợp đồng thôi `ACTIVE`; người ấy đã nghỉ việc, còn lịch nghỉ mới ghi thì chưa; HR đóng tay kèm ghi chú | `/employees/<id>?tab=contracts` |
| `PROBATION_DUE` · `PROBATION_DUE` | thử việc còn ≤ 7 ngày | bàn nhân sự và quản lý trực tiếp | 3 · 1 | hợp đồng chính thức bắt đầu; người ấy đã nghỉ việc; đóng tay | hồ sơ người ấy; bản của quản lý không mở hợp đồng |
| `TASK_ASSIGNED` · `TASKS` | lượt nhận việc hay nghỉ việc mở: mọi việc của lượt cùng lúc | việc `SELF` → chính người ấy; `MANAGER` → người phụ trách, không còn ai phụ trách có đăng nhập đang dùng thì bàn nhân sự; `HR` → `ADMIN`, `HR`; ngoài việc `SELF`, không bao giờ chính người đang nhận hay nghỉ việc | ngày hạn và một ngày sau, quá hạn thì `WARNING` | việc xong → `DONE` (`COMPLETED`); lượt không còn → `EXPIRED` | tab nhận việc của hồ sơ; việc `SELF` mở `/me` |
| `DOCUMENT_TO_SIGN` · `DOCUMENTS` | phát hành một phiên bản; người vào đối tượng sau đó, ở lượt quét hằng ngày | chính người ấy, mỗi người một việc, rải qua hàng đợi | 3 · 7 ngày từ lúc phát hành | ký nhận → `DONE` (`SIGNED`); có phiên bản mới hơn, tài liệu ngừng dùng, hay người ấy rời đối tượng → `EXPIRED`; tài liệu dùng lại hay người ấy vào lại đối tượng khi chưa ký bản mới nhất → việc mở lại | `/me/documents?doc=<id phiên bản>` |
| `KIOSK_ALERT` · `KIOSK` | `CRITICAL`: mất kết nối quá `KIOSK_OFFLINE_ALERT_MINUTES`, lỗi `*_FAULT`, `FACEDB_CORRUPT`, `MODEL_LOAD_FAILED`; `ACTION`: máy mới chờ duyệt; `WARNING`: `OTA_FAILED`, `OTA_ROLLED_BACK`, loạt giả mạo, loạt mặt lạ | `ADMIN`; mất kết nối thì thêm một thư | — | nối lại → `CLEARED`; duyệt → `DONE` (`APPROVED`); thu hồi → `DONE` (`REJECTED`), mọi việc khác của máy ấy `CLEARED`; loạt đã yên → `CLEARED`; lỗi và cập nhật hỏng → `CLEARED` khi máy cho thấy đã chạy lại (dưới bảng), và `ADMIN` vẫn đóng tay được | `/devices/<id>` |
| `BACKUP_ALERT` · `BACKUP` | lượt canh sao lưu thấy hỏng (§9.22.2), `CRITICAL` | `ADMIN`; thư vẫn đi | — | lượt canh sau không còn mã hỏng nào → `CLEARED` | chi tiết ngay trên trang thông báo |
| `RELEASE_AVAILABLE` · `RELEASES` | một bản firmware hay model lên server mà còn máy đã duyệt chạy bản cũ hơn nó (§7.7) | `ADMIN` | — | mọi máy đã duyệt đã lên → `DONE` (`COMPLETED`); bản mới hơn cùng loại lên, hay file bản ấy bị dọn → `EXPIRED` | `/devices` |
| `FACE_RECAPTURE` · `RECAPTURE` | một kiosk người ấy được gán chạy model nhận diện mới hơn mọi bộ mẫu người ấy có (§7.5) | chính người ấy | — | có bộ mẫu trên model ấy hay mới hơn → `DONE` (`COMPLETED`); không còn kiosk nào như vậy — bị gỡ khỏi máy, xoá sinh trắc, máy về model cũ → `CLEARED` | `/me` |
| `ATTENDANCE_EXCEPTION` · `ATTENDANCE` | lượt dựng ngày (§9.8) thấy một ngày lệch | chính người ấy | — | ngày được sửa; một đơn đã duyệt phủ ngày ấy; người ấy bấm *Không cần giải trình*; kỳ lương của ngày ấy chốt → `EXPIRED` | `/me/attendance?day=<ngày>` |
| `TEAM_ATTENDANCE` · `TEAM_ATTENDANCE` | đầu ngày, sau giờ vào ca sớm nhất trong phạm vi cộng 30 phút | mỗi quản lý cho cây của mình; bàn nhân sự cho cả công ty | — | hết ngày → `EXPIRED` | hôm nay: tên của những người bản tin đếm, nhóm cần hỏi trước đứng trước. Có người vắng không đơn hay chưa chấm thì trang chủ người xem cuộn tới thẻ của nhóm (`?focus=today`, sau khi trang tải xong, vì trên điện thoại thẻ ấy nằm dưới hộp chờ duyệt) và mở sẵn danh sách vắng (`&who=absent`): bảng tên trên trang tổng quan, tab "Vắng" — hay "Chưa chấm" khi chưa ai quá giờ — trên thẻ nhóm của quản lý. Không ai vắng mà có người đi muộn thì trang chấm công của hôm nay lọc người đi muộn. Chỉ còn người nghỉ phép thì cũng thẻ ấy mở danh sách nghỉ (`&who=onLeave`). Ngày đã qua: ngoại lệ của ngày ấy trong bảng công. Mọi đường đều trong phạm vi người xem |

Tám thứ trong bảng cần nói thêm:

- **Việc nhận việc** (`tasks:<id việc>`) mở cho mọi việc của một lượt ngay khi lượt mở, dù lượt do bàn
  nhân sự mở tay hay mở theo tuyển dụng và nghỉ việc (§9.14). Người phụ trách là người ghi trên việc lúc
  lượt mở; quản lý đổi sau đó thì việc vẫn của người đã nhận nó.
- **Tài liệu là một việc mỗi người**, vì mỗi người ký riêng: người này ký không làm xong việc của người
  kia. Phát hành rải qua job `notice-documents` trên hàng đợi `notify`, lô 1.000 người. Lượt quét hằng
  ngày nhắc ở mốc, mở việc cho người mới vào đối tượng, và đóng việc của phiên bản cũ hay của người đã
  rời đối tượng.
- **Sao lưu là một việc cho cả đợt hỏng**, khoá `backup:<ngày lượt canh đầu tiên thấy hỏng>`. `facts`
  mang các mã đang hỏng và đổi theo từng lượt canh; lượt canh không còn mã nào thì việc `CLEARED`.
- **Loạt giả mạo, loạt mặt lạ** là một kiosk ghi từ `KIOSK_SPOOF_BURST` lượt `SPOOF_DETECTED`, hay từ
  `KIOSK_UNKNOWN_BURST` lượt `UNKNOWN_FACE`, trong `KIOSK_BURST_WINDOW_MINUTES` phút. Mỗi kiosk mỗi
  loạt một việc mở, khoá `kiosk:<id máy>:<loạt>`; nó đóng khi kiosk yên một khoảng khai ở bảng tra,
  mặc định 60 phút.
- **Lỗi và cập nhật hỏng đóng khi máy cho thấy đã chạy lại**, mỗi mã theo bằng chứng của nó, vì im
  lặng một mình không nói gì về một bộ phận chỉ làm việc khi có người đứng trước máy:
  - `MODEL_LOAD_FAILED`, `FACEDB_CORRUPT`: máy khởi động lại sau lần báo, và qua khoảng ổn định khai ở
    bảng tra (mặc định 10 phút) sau `BOOTED` ấy mà không báo lại; hai mã này chỉ báo ngay lúc khởi động.
  - `CAMERA_FAULT`: máy cho một kết quả nhìn mặt sau lần báo (một lượt chấm công, `SPOOF_DETECTED`,
    `UNKNOWN_FACE` hay `QUALITY_REJECTED`) và không báo lại từ đó.
  - `STORAGE_FAULT`: một lượt chấm công của máy tới server sau lần báo.
  - `TOF_FAULT` và các mã `*_FAULT` còn lại: máy online liền một khoảng yên như của loạt mà không báo
    lại. ToF đọc liên tục cả lúc máy ngủ, nên còn hỏng là còn báo, mỗi phút một lần.
  - Cập nhật hỏng (`OTA_FAILED`, `OTA_ROLLED_BACK`): một lần cập nhật sau của máy cài xong, hay máy không
    còn chạy bản nào cũ hơn bản mới nhất.

  Lỗi tái phát thì việc mở lại dưới khoá cũ và `ADMIN` được báo lại.
- **Lệch công là một việc mỗi người mỗi ngày** (`attendance:<id nhân viên>:<ngày>`), mở khi ngày có ít
  nhất một trong năm điều: đi muộn quá ân hạn của ca, về sớm, thiếu lượt vào hay lượt ra, vắng mà
  không có đơn đã duyệt, ở lại quá giờ ca từ ngưỡng của bảng tra mà không có đơn tăng ca đã duyệt
  (§9.17 mục 2). `facts` mang ngày và các mã lệch kèm số phút, và dòng gọi tên chúng: *Đi muộn 17 phút
  · thiếu lượt ra*. Nút *Giải trình* mở đơn `ATTENDANCE_FIX` điền sẵn ngày ấy; *Không cần giải trình*
  đóng việc bằng đường đóng tay, người làm là chính người ấy — hàng đợi duy nhất mà người đóng tay là
  người được nói tới. Lượt dựng đêm mở việc lặng lẽ; lượt đẩy 8:30 đẩy mỗi người một lần cho các ngày
  thiếu lượt chấm hay vắng. Sửa ngày, một đơn đã duyệt phủ ngày ấy, hay lượt dựng lại xoá hết chỗ lệch
  thì việc `CLEARED`; kỳ lương của ngày ấy khoá thì `EXPIRED`; dựng hai lần không mở thêm gì.
- **Tổng hợp nhóm** đếm đi muộn, chưa chấm, vắng không đơn và nghỉ phép của phạm vi người nhận (§9.4),
  mỗi người nhận một việc mỗi ngày (`team-attendance:<id đăng nhập>:<ngày>`, chủ thể là chính đăng nhập
  ấy). Lượt quét chạy mỗi mười lăm phút trong buổi sáng mở việc khi giờ vào ca sớm nhất trong phạm vi cộng
  30 phút đã qua, đẩy một lần, và việc của ngày trước `EXPIRED` khi ngày mới tới.
- **Bản phát hành là một việc mỗi bản** (`releases:<id bản>`), `facts` mang loại, phiên bản và bản ấy có
  đổi model nhận diện không. Việc mở ngay khi `POST /releases` ghi một bản mới mà còn máy đã duyệt chạy
  bản cũ hơn; không máy nào cần thì không mở. Lượt canh kiosk năm phút một lần đóng việc khi mọi máy đã
  lên. Bản mới hơn cùng loại tới thì việc của bản cũ `EXPIRED`, vì nút Cập nhật luôn đưa máy tới bản
  mới nhất.
- **Lấy mặt lại là một việc mỗi người** (`recapture:<id nhân viên>`, của chính người ấy). Cùng lượt canh
  năm phút tìm người có một kiosk đã duyệt, cặp chưa bị gỡ, chạy model nhận diện mới hơn mọi bộ mẫu
  người ấy có. "Mới hơn" so theo lúc bản model mang model ấy lên server; model chưa từng lên server tính
  là cũ hơn mọi model đã lên. Model của lần chụp gần nhất (`Employee.embeddingVersion`) tính như một bộ
  người ấy có, kể cả khi lượt dọn đêm đã xoá bộ ấy: cả đội đổi model xong thì đêm ấy bộ cũ đi, và việc
  nhắc không được đi theo nó trước khi người ta kịp chụp. Người chưa từng có mặt, hay đã bị xoá sinh
  trắc, không vào đây, vì lần chụp đầu là việc của bàn nhân sự. `facts` mang model cần chụp; việc đóng
  `DONE` khi người ấy có bộ trên model ấy hay một model mới hơn, còn lại là `CLEARED`. Việc mở trang
  `/me`, nơi một thẻ đọc `GET /enrollments/me`, nêu tên các kiosk ấy và cách chụp: trên màn kiosk mở
  menu, chọn *Thêm người*, chọn tên mình rồi nhìn thẳng vào camera. Chụp ở một máy là đủ, vì mẫu lan
  sang mọi máy cùng model.

**Tin.** Tin không có trạng thái chung, nên không có việc đi kèm.

| `kind` | Nói gì | Tới ai | Mở trang | Mặc định |
|---|---|---|---|---|
| `REQUEST_DECIDED` | việc tôi gửi đã có kết quả — đơn, tạm ứng, giấy xác nhận, đổi thông tin, người phụ thuộc | người gửi | đúng bản ghi | bật cả hai kênh |
| `REQUEST_STALLED` | việc tôi gửi đã chờ N ngày (§9.17 mục 12) — một dòng mỗi việc, nổi lại ở mỗi mốc | người gửi | đúng bản ghi | bật cả hai kênh |
| `DISPUTE_ANSWERED` | khiếu nại của tôi đã có trả lời | người khiếu nại | `/me/payslips?slip=<id>` | bật cả hai kênh |
| `PAYSLIP_ISSUED` | phiếu lương của tôi đã phát | người nhận | `/me/payslips?slip=<id>` | bật cả hai kênh |
| `ADVANCE_PAID` | khoản tạm ứng của tôi đã chi | người xin | `/me/requests?tab=advances` | bật cả hai kênh |
| `PAYROLL_RUN_DONE` | lượt chạy lương tôi bấm đã xong kèm số phiếu, hay hỏng (`WARNING`); `facts` mang lúc xong, nên chạy lại cùng một bản nháp là một lần nói nữa | người bấm chạy | kỳ lương ấy | bật cả hai kênh |
| `UPDATE_FINISHED` | lần bấm Cập nhật của tôi cho một kiosk đã cài xong mọi bước; `facts` mang firmware và model máy đang chạy, nên lần cập nhật sau của cùng máy là một lần nói nữa. Gom theo người như `SHIFT_CHANGED`, vì một lần *Cập nhật tất cả* xong ở nhiều máy cùng lúc. Bước hỏng không thành tin này: việc `KIOSK_ALERT` đã báo | người bấm | `/devices/<id>` | bật cả hai kênh |
| `CONTRACT_ENDING` | hợp đồng của tôi sắp hết hạn | người ký | — | **tắt** cả hai kênh, tới khi `/me` có thẻ hợp đồng: một tin mở ra trang không nói gì về hợp đồng là một ngõ cụt (§9.15 luật 1), còn bàn nhân sự đã có việc `CONTRACT_DUE` |
| `PUNCH_RECORDED` | một lượt chấm của tôi vừa được nhận: giờ của chính lượt ấy, kiosk nào, có tới muộn vì đồng bộ trễ không | chính người ấy | — | **không ghi dòng nào**: bảng chấm công đã là bản ghi, và ba mươi nghìn người hai lượt một ngày thì chép đôi nó. Ứng dụng đang mở hiện một toast qua feed; đẩy phải tự bật |
| `DAY_CORRECTED` | ngày công của tôi được người khác sửa: ai, lúc nào | chính người ấy | `/me/attendance?day=<ngày>` | bật cả hai kênh |
| `SHIFT_CHANGED` | ca của tôi từ ngày X đổi — chỉ ngày từ hôm nay trở đi, gom theo người trong `NOTICE_PUSH_GATHER_SECONDS` | chính người ấy | `/me/shifts` | bật cả hai kênh |
| `TIMESHEET_MONTH_CLOSED` | bảng công tháng của tôi đã chốt, vì kỳ lương giữ nó đã khoá | mọi người trong kỳ | `/me/attendance?month=<tháng>` | trong ứng dụng bật, đẩy tắt |

Mọi việc đẩy mặc định **bật**, với một ngoại lệ có lý do: lệch công chỉ đẩy khi ngày thiếu lượt chấm
hay vắng không đơn — hai thứ đổi tiền lương — còn đi muộn, về sớm, ở lại không đăng ký thì nằm trong
chuông mà không rung máy. Mỗi người tối đa một lần đẩy lệch công mỗi ngày, gom lại gửi 8:30 sáng hôm sau
theo `APP_TIMEZONE`. Tổng hợp nhóm đẩy một lần mỗi ngày. Đơn `ATTENDANCE_FIX` là đơn từ, nên nó đi đúng
đường `REQUEST_WAITING` và `REQUEST_DECIDED` như bốn loại kia, không có loại riêng. `DAY_CORRECTED` tới
khi **người khác** sửa ngày; một đơn của chính người ấy được duyệt rồi ghi vào ngày thì họ đã nghe qua
`REQUEST_DECIDED`.

**Thêm một loại là một giá trị enum, hai dòng bảng tra, hai câu.** `NoticeKind` thêm một giá trị;
`notifications/notice-kinds.ts` ở backend thêm một dòng — nhóm, mức, người nhận, mốc nhắc, điều kiện
đóng, mặc định từng kênh, khoá `facts` được phép; `components/notifications/kinds.ts` ở frontend thêm
một dòng — biểu tượng, câu, đường mở; mỗi catalogue thêm một câu. Chữ màn khoá sinh từ chính hai câu
ấy. Cả hai bảng tra là `Record` phủ kín enum nên thiếu một dòng là lỗi biên dịch, và
`tools/check_notice_kinds.py` soát enum, hai bảng tra, hai catalogue và chữ màn khoá cùng khớp nhau.
Số loại không có trần: thứ giữ chuông khỏi ồn là nhóm người nhận hẹp và mặc định tắt của từng loại,
không phải một con số đếm loại.

**Câu dựng ở phía đọc, và dòng không có chỗ cho câu hay tiền.** `Notification` và `NoticeItem` không có
cột chữ tự do: `kind`, chủ thể, và `facts` — một `jsonb` nhỏ mà bảng tra khai khoá và kiểu cho từng
loại (mã, số, ngày), bộ ghi kiểm theo khai báo ấy trước khi ghi. Lý do HR ghi khi sửa công nằm ở ngày
công, không chép vào tin. Câu hiển thị dựng ở frontend cho chuông và ở service worker cho màn khoá, cả
hai lấy chữ từ catalogue — không có cột nào để lỡ tay nhét một số tiền vào.

**Tin nhắm vào tài khoản đăng nhập, không nhắm vào hồ sơ nhân viên.** Thứ mở chuông ra đọc là một
phiên đăng nhập, và không phải đăng nhập nào cũng là một nhân viên: §9.4 mở được tài khoản chỉ bằng
email và vai, nên một quản trị viên có thể không có dòng nào trong `Employee` — mà quản trị viên chính
là một nơi §9.15 gửi đơn không có ai ở trên tới. Nên `Notification` và
`NotificationPreference` khoá theo `userId`. Người nghỉ việc vẫn tra lại được, vì §9.14 giữ cả hồ sơ
lẫn tài khoản — tài khoản chỉ bị khoá, không bị xoá. Cái giá là một người đổi tài khoản không mang
theo tin cũ; đổi lại, **không có đường nào để một tin gửi vào chỗ không ai đọc**.

**Đánh dấu: người đọc làm gì, hệ tự làm gì.**

| Ai | Thao tác | Kết quả |
|---|---|---|
| người đọc | đọc · chưa đọc · đọc hết theo đúng bộ lọc đang xem | chỉ dòng của chính họ |
| người đọc | cất · bỏ cất | dòng rời chuông; việc còn mở **vẫn nằm trong hộp chờ duyệt và vẫn được nhắc** — cất là dọn mắt, không phải giao việc đi |
| người trong nhóm | *Tôi nhận việc này* · bỏ nhận | cả nhóm thấy ai đang làm; tự hết sau `NOTICE_CLAIM_HOURS`. Chỉ có ở khiếu nại, giấy xác nhận, hợp đồng, thử việc — những việc mất hơn một lần bấm; đơn từ và tạm ứng quyết trong một lần bấm nên không có gì để giành |
| người trong nhóm | đóng tay, kèm kết quả và ghi chú | chỉ ở loại không có đường quyết nghiệp vụ: kiosk, hợp đồng, thử việc; có dòng audit (§9.24) |
| hệ | người đọc mở một bản ghi | mọi tin của họ về bản ghi ấy thành đã đọc |
| hệ | việc đóng | dòng của mọi người nhận thành đã đọc |
| hệ | việc tới mốc nhắc | dòng thành chưa đọc, ra khỏi chỗ cất, đẩy lại cùng thẻ |
| hệ | người nhận ra khỏi nhóm: đổi người duyệt, đổi vai | dòng ghi `leftAt`, hiện *Đã chuyển cho người khác*, thôi tính vào mọi số đếm |

**Ba con số, ba câu hỏi, không con số nào đứng thay con số khác.**

| Con số | Ở đâu | Đếm gì |
|---|---|---|
| chuông | thanh trên | dòng chưa đọc, chưa cất, chưa rời nhóm |
| *Cần xử lý* | tab đầu của chuông và của trang thông báo | việc đang mở mà người xem nằm trong nhóm |
| hộp chờ duyệt | thanh trên, cạnh chuông | tổng thật của các hàng đợi (§9.10), đọc từ bảng nghiệp vụ chứ không từ bảng thông báo |

Với `ADMIN`, chuông chuyển đỏ khi còn một việc `CRITICAL` đang mở: một kiosk chết hay một bản sao lưu hỏng
không được chìm giữa hai mươi đơn nghỉ. Vẫn là một dấu ở góc chuông: con số chưa đọc đổi sang màu đỏ, và
khi không còn gì chưa đọc thì một chấm đỏ đứng đúng chỗ con số. Không có dấu thứ hai tách khỏi chuông.

**Dữ liệu.**

```
NoticeItem    id · key (duy nhất) · queue · subjectType · subjectId · employeeId · level
              · state · outcome · actorId · claimedById · claimedAt · dueAt · lastMark
              · facts · openedAt · closedAt
Notification  id · userId · kind · itemId · subjectType · subjectId · subjectEmployeeId
              · dedupKey · facts · remindCount · remindedAt · readAt · archivedAt · leftAt · createdAt
```

- `queue` là tên các hàng đợi của hộp chờ duyệt cộng những hàng đợi không qua hộp: `CONTRACTS_DUE`,
  `PROBATION_DUE`, `TASKS`, `DOCUMENTS`, `KIOSK`, `BACKUP`, `ATTENDANCE`, `TEAM_ATTENDANCE`, `RELEASES`,
  `RECAPTURE`.
  `employeeId` là người mà việc nói về, để phạm vi lúc đọc có chỗ bám; khoá ngoại tới `Employee`,
  cùng `subjectEmployeeId` của `Notification`.
- Giá trị của `queue`, `subjectType` và `outcome` vào lược đồ cùng migration với loại tin đầu tiên
  dùng nó, như chính `NoticeKind`: lược đồ không giữ tên của thứ chưa ai sinh ra.
- `subjectId` mang đúng một trong năm dạng — uuid, số nguyên, ngày, `<id nhân viên>:<ngày>` cho một
  người–ngày, và mã kiosk đúng mẫu `deviceId` của hợp đồng nhịp tim, chỉ khi chủ thể là một kiosk — và
  một `CHECK` giữ năm dạng ấy, để chủ thể không bao giờ là một câu. Một `CHECK` nữa giữ `closedAt` của
  việc: có khi và chỉ khi việc không còn `OPEN`.
- `level` là `INFO` · `ACTION` · `WARNING` · `CRITICAL`. `outcome` là động từ của kết quả — `APPROVED`,
  `REJECTED`, `ISSUED`, `UPHELD`, `PAID`, `RENEWED`, `SIGNED`, `COMPLETED`, `RESOLVED` … — đủ để dựng
  *Đã được X ‹duyệt› lúc T*. Nhóm của một tin (đơn từ, lương, nhân sự, chấm công, hệ thống) suy từ loại qua bảng
  tra, không lưu.
- `dedupKey` của một dòng việc là chính `key` của việc; của một tin là `<loại>:<loại chủ thể>:<id chủ
  thể>` viết thường nối gạch ngang, như `request-decided:request:<id đơn>`.
- Chỉ mục: `NoticeItem(state, queue)`, `NoticeItem(subjectType, subjectId)`, `Notification(itemId)`,
  `unique(userId, dedupKey)`, và một chỉ mục từng phần viết tay `(userId) WHERE readAt IS NULL AND
  archivedAt IS NULL AND leftAt IS NULL` cho số trên chuông — câu hỏi chạy nhiều nhất của cả phần này.

**Chống trùng nằm ở cơ sở dữ liệu, không ở phép đọc trước khi ghi** (§9.23 luật 1 và 3).
`unique(userId, dedupKey)` cộng `createMany({ skipDuplicates })`: một tin giao hai lần, hay hai lượt
quét chạy song song, vẫn ra một dòng mỗi người. Mốc nhắc do câu lệnh giành lấy —
`UPDATE "NoticeItem" SET "lastMark" = $mốc WHERE "id" = $id AND ("lastMark" IS NULL OR "lastMark" < $mốc)`
— rồi đếm dòng đổi, và chỉ lượt thắng mới đẩy. Lượt quét so **mốc cao nhất đã qua**, không so *đúng
hôm nay*: một ngày máy chủ tắt không làm mất mốc, hôm sau nói đúng một lần. Tin theo mốc —
`REQUEST_STALLED`, `CONTRACT_ENDING` — cũng một dòng mỗi chủ thể: lần ghi sau mang `facts` khác thì
dòng ấy thành chưa đọc, tăng `remindCount`, và ra khỏi chỗ cất nếu kênh trong ứng dụng của loại ấy
đang bật; cùng `facts` thì không gì đổi.

**Tắt kênh trong ứng dụng vẫn ghi dòng, chỉ là dòng ấy đã cất.** Dòng ấy là thứ chống trùng và là câu
trả lời cho *ai đã được báo*; không ghi thì lần giao lại sinh một tin mới, và câu hỏi ấy hết chỗ trả
lời. Người tắt không thấy nó trong chuông và không nhận đẩy. Với việc thì kênh trong ứng dụng **khoá
bật** (`NOTICE_CHANNEL_LOCKED`): tắt được tiếng của một việc mình đang giữ, không tắt được chính việc.

**API.** Mọi đường nằm dưới `/notifications`, và người gọi chỉ đọc, ghi dòng của chính mình.

| Đường | Làm gì |
|---|---|
| `GET /notifications` | `status` (`unread` · `action` · `all` · `archived`), `category`, `from`, `to`, `search` theo tên hay mã người, `cursor`, `take` → `{ rows, total, totalIsExact, next }`, qua phép thử 5.000 dòng (§9.12). Mỗi dòng mang `item` — trạng thái, kết quả, tên người xử lý, lúc xong, ai đang nhận, hạn — và `subject` — người, mã, phòng ban, ngày — dựng lúc đọc |
| `GET /notifications/counts` | `{ unread, action, critical }` |
| `POST /notifications/read` · `/unread` · `/archive` · `/unarchive` | nhận `ids`, hoặc `all` kèm bộ lọc đang xem, hoặc `subject`; trang bản ghi gọi dạng cuối lúc mở |
| `GET /notifications/:id` | một dòng, cho trang mà tin đẩy và thư trỏ tới |
| `GET /notifications/items/:key` | trạng thái việc, cộng *ai được báo, ai đã đọc* chỉ cho nhóm và `ADMIN` — người gửi không thấy phần ấy; người ngoài nhận `404` |
| `POST`, `DELETE /notifications/items/:key/claim` · `POST /notifications/items/:key/resolve` | nhận, bỏ nhận, đóng tay |
| `GET`, `POST /notifications/preferences` | chỉ những loại vai ấy nhận, mỗi ô kèm `mutable` |
| `GET /notifications/subscriptions` · `DELETE /notifications/subscriptions/:id` | các máy đang nhận đẩy của chính mình, gỡ từng máy |
| `POST /notifications/sweeps/:name` | `ADMIN` chạy ngay một lượt quét |

Mỗi hàng đợi có đường đọc một bản ghi — `GET /certificates/:id`, `/profile-changes/:id`,
`/payslip-disputes/:id`, `/advances/:id`, `/dependents/:id` theo phạm vi `deskOrSelfEmployeeIds` như
chính danh sách của chúng, cạnh `GET /requests/:id` theo cây — để `?open=` mở đúng bảng quyết định
kể cả khi việc không nằm trên trang đầu của hàng đợi, và nói được *ai đã xử lý*. Mã mới:
`NOTICE_NOT_FOUND`, `NOTICE_ITEM_CLOSED`, `NOTICE_ITEM_NOT_RESOLVABLE`, `NOTICE_CHANNEL_LOCKED`; ghi một
ô bật tắt mà vai ấy không nhận trả `NOTICE_NOT_FOUND`, ghi kênh đã khoá trả `NOTICE_CHANNEL_LOCKED`. Mọi
đường quyết trả lời *đã có người xử lý* bằng **`409`** — đơn từ, tạm ứng, giấy xác nhận, đổi thông
tin, khiếu nại, người phụ thuộc, kể cả bước chi của tạm ứng và một lệnh rút tới sau lệnh quyết: một ý
một mã trạng thái, để giao diện có đúng một nhánh đổi nó thành khối *Đã được X duyệt*. Mỗi hàng đợi
giữ mã của nó cho câu chữ — `REQUEST_ALREADY_DECIDED`, `ADVANCE_ALREADY_DECIDED`,
`CERTIFICATE_ALREADY_DECIDED`, `PROFILE_CHANGE_DECIDED`, `DISPUTE_ALREADY_ANSWERED`, người phụ thuộc
dùng mã của đơn từ — còn giao diện rẽ nhánh theo `409`, không theo mã.

**Realtime: tin chỉ mang tham chiếu, và chỉ tới người đang giữ dòng.** Tin `notice` của feed (§9.4)
có bốn dạng:

| `op` | Mang gì | Tới ai |
|---|---|---|
| `new` | `id`, `kind`, `category` | đúng một tài khoản, mọi máy của nó |
| `item` | `key`, `state`, `outcome`, `actorId`, `at` | mọi tài khoản đang giữ một dòng của việc ấy, mọi máy |
| `read` | `ids` hoặc `all` | các máy khác của chính tài khoản vừa đọc |
| `punch` | `ts`, `deviceId`, `delayed` — lượt tới trễ vì kiosk ghi lúc mất mạng | mọi máy của chính người chấm, khi kênh trong ứng dụng của `PUNCH_RECORDED` bật; đây là toast của loại không có dòng |

Thứ tự là commit nghiệp vụ → đóng việc → tin `notice` → tin `change` mà bộ chặn phát như mọi lần ghi
(§9.4); đảo hai bước giữa thì máy thứ hai hỏi lại và đọc đúng bản cũ. Gateway giữ một chỉ mục tài khoản
→ ổ cắm để mỗi lần báo không phải duyệt mọi ổ đang mở. Trình duyệt chỉ xoá khoá của nhóm mà tin nói tới;
một lần rải tới năm trăm người thì mỗi trình duyệt chờ ngẫu nhiên 0–3 giây rồi mới hỏi lại, để API không
nhận năm trăm lượt hỏi trong cùng một giây.

**Đẩy đi qua hàng đợi, không đi trong request.** Rải tin và gửi đẩy là job `notice-fanout` trên hàng
đợi `notify`: lô 1.000 người, `attempts` cộng `backoff`, idempotent theo `dedupKey`. Chốt một kỳ ba mươi
nghìn phiếu vì thế trả lời khi kỳ đã chốt, không đợi ba mươi nghìn lần gọi nhà cung cấp (§9.9 luật 5).

- **Thân tin đẩy là tham chiếu**: `{ v: 2, id, kind, category, count, locale, tag, renotify }`, và tin
  gom từ hai dòng trở lên mang thêm `gathered` (`work`, `news` hay `mixed`) để màn khoá nói đúng là
  việc hay tin, chạm vào thì mở danh sách chưa đọc. `tag` là khoá của việc, chỉ gồm chữ khoá, không
  chứa được tên. Không tên, không số tiền — màn khoá là chỗ người cầm máy hộ cũng đọc được; con số
  nằm sau lần đăng nhập, cùng lý do §9.11 không đính phiếu vào thư.
- **Một thẻ cho một việc**: tin sau của cùng việc thay tin trước trên màn khoá, lần nhắc dùng
  `renotify` để máy vẫn rung. Việc đóng thì **không đẩy thêm** — một tin "đã xong" lúc nửa đêm chỉ
  đánh thức người không còn việc gì — còn ứng dụng đang mở thì tự đóng các tin cùng thẻ trên máy.
- **Bàn nhận đẩy đã gom**: tin cho `ADMIN`, `HR`, `PAYROLL` gom trong `NOTICE_PUSH_GATHER_SECONDS` thành
  một tin *4 việc mới đang chờ bạn*. `SHIFT_CHANGED` gom theo người ở mọi vai, vì một lần xếp ca hàng loạt
  sinh nhiều dòng cho cùng một người. Mức `CRITICAL` không bao giờ bị gom hay giữ lại.
- **Chạm là mở `/[locale]/notifications/open/<id>`**: trang ấy đánh dấu đã đọc rồi chuyển tới đúng bản
  ghi bằng **một** bảng đường mở ở frontend — không có bảng thứ hai trong service worker để lệch. Loại
  không có dòng — chỉ `PUNCH_RECORDED` — đẩy với `id` rỗng, và chạm mở
  `/[locale]/notifications/open/none?kind=<loại>`: trang ấy chuyển theo chính bảng ấy, không đánh dấu gì.
- **Chữ màn khoá sinh lúc build** từ `messages/{vi,en}.json` ra `public/sw-words.js`, mang ba dòng đầu
  của file sinh (CLAUDE.md §2.9); không ai gõ câu vào service worker.
- **Không có giờ yên lặng mặc định, không có bản tin gộp buổi sáng.** Ai thấy ồn thì tắt đẩy của đúng
  loại ấy, và mức `CRITICAL` không bị giữ.

**Thư không phải một kênh để bật: nó đi theo việc, không theo thông báo.** Phiếu lương ở §9.11, liên
kết mật khẩu ở §9.4, cảnh báo sao lưu ở §9.22.2, và thêm đúng một thư: kiosk mất kết nối quá
`KIOSK_OFFLINE_ALERT_MINUTES` thì báo `ADMIN`, vì lúc ấy có thể không ai mở dashboard. Dựng thêm một
kênh thư cho các loại trên là gửi hai lần cùng một tin. `EMAIL` ở lại trong `NoticeChannel` để các dòng
đã ghi còn đọc được, nhưng bảng bật tắt chỉ chào hai kênh có người giao: một ô bật lên mà không giao
được gì thì tệ hơn là không có ô ấy, đúng loại sai âm thầm §9.4 gọi tên ở chỗ vai mặc định.

| Kênh | Mặc định | Tắt được không |
|---|---|---|
| Trong ứng dụng | bật, trừ những loại ghi *tắt* ở bảng tin | tin thì được — dòng vẫn ghi, ở dạng đã cất; việc thì **không** |
| Đẩy tới máy | như cột *Mặc định* của bảng tin, và bật cho mọi việc trừ ngoại lệ lệch công | được, từng loại; `ADMIN` vẫn nhận việc của mọi bàn và tắt được đẩy theo nhóm |

Trang Cài đặt chỉ liệt kê những loại vai ấy nhận, chia theo nhóm, cộng danh sách máy đang nhận đẩy kèm
nút gỡ từng máy.

**Chuông và trang `Thông báo`.** Trên máy tính, chuông mở một bảng 400 px có ba tab — *Cần xử lý*,
*Chưa đọc*, *Tất cả*. Mỗi dòng mang biểu tượng nhóm, một câu gọi tên người và việc (*Nguyễn Văn A ·
Nghỉ phép 03–04/10 · 2 ngày*), một nhãn trạng thái có chữ (*Chờ xử lý · 3 ngày*, *Đã được Trần B duyệt ·
08:12*, *Người gửi đã rút*, *Đã chuyển*), chấm chưa đọc và menu `⋯`; chân bảng có *Đánh dấu đã đọc hết*
và *Xem tất cả*. Trên điện thoại, chuông là đường tới trang. Trang `Thông báo` có tab kèm số, tìm theo
tên hay mã người, lọc theo nhóm và ngày, chọn nhiều dòng để đánh dấu đọc, chưa đọc hay cất, thẻ thay
bảng trên điện thoại, và *Tải thêm* kèm tổng. Hộp chờ duyệt đọc `open` trên đường dẫn và mở đúng bảng
quyết định của việc ấy; việc không còn chờ thì bảng ấy là khối chỉ đọc *Đã được X duyệt lúc T · ghi
chú*, và một `409` cũng rơi về đúng khối ấy.

**Một máy là một đăng ký, và đăng ký đi theo phiên.** `PushSubscription` khoá theo `endpoint`: điện
thoại và máy tính của một người là hai đăng ký. Đăng xuất gỡ đúng đăng ký của máy ấy, ở máy chủ và ở
chính trình duyệt, để một máy dùng chung không đưa tin của người trước lên màn khoá cho người sau.
Khoá tài khoản hay nghỉ việc gỡ mọi đăng ký của tài khoản ấy, cùng lúc với việc đóng phiên (§9.23).
Nhà cung cấp trả `404` hay `410` là đăng ký đã chết: xoá ngay, không thử lại, vì nó sẽ không bao giờ
sống lại.

**Một thông báo hỏng không được làm hỏng việc nó mô tả.** Duyệt một đơn xong mà không gửi được tin thì
đơn **vẫn đã duyệt**, và việc vẫn đóng ở lượt đối soát — cùng luật với `AuditService`: mất một lời nhắn
còn hơn huỷ việc đã làm.

**Giữ bao lâu.** Dòng `Notification` sống `NOTICE_KEEP_DAYS` ngày, mặc định 180, tính từ lúc đọc hay
từ lúc việc của nó đóng. Việc đang mở và các dòng của nó **không bao giờ bị xoá**. Việc đã đóng của
hàng đợi không mở lại giữ dòng `NoticeItem` làm dấu, để lượt quét không mở lại nó; chỉ các dòng
`Notification` của nó bị dọn. Lượt dọn chạy mỗi đêm theo lô (§9.22.7). Chuông là chỗ xem lại, không phải sổ: sổ là bảng nghiệp vụ và nhật ký kiểm toán.

**Đổi lược đồ theo luật nở rồi co (§9.22.3c).** Nở: kiểu enum mới, và giá trị mới của enum sẵn có ở
migration riêng bằng `ALTER TYPE … ADD VALUE`; bảng `NoticeItem`; cột mới, mọi cột mới của
`Notification` để trống được hay có mặc định, vì bản đang chạy còn ghi dòng theo hình dạng cũ; chỉ mục.
Đổ dữ liệu, mỗi câu chỉ chọn dòng chưa xong nên chạy lại được:

- chủ thể suy từ tám cột tham chiếu sẵn có; `payslipId` của một tin khiếu nại thành khiếu nại trên phiếu
  ấy gần lúc tin được ghi nhất — lúc gửi với tin chờ, lúc trả lời với tin đã trả lời; tin phiếu lương
  chỉ mang kỳ thành phiếu cũ nhất của chính người nhận trong kỳ ấy; `facts` lấy từ `daysLeft`,
  `daysWaited` và `approved`;
- mỗi chủ thể có `REQUEST_WAITING` thành một việc — tạm ứng thành việc duyệt hay việc chi theo
  `approved` của dòng — và mỗi chủ thể đang chờ mà chưa ai được báo cũng thành một việc, nhóm của nó dựng
  ở lượt đối soát đầu tiên; trạng thái, kết quả và người xử lý suy từ bảng nghiệp vụ, dòng nghiệp vụ không
  còn thì `EXPIRED`; việc đã đóng thì dòng của nó đã đọc từ lúc đóng;
- `dedupKey` có mặt trên mọi dòng trước khi ràng buộc duy nhất ra đời, dòng không suy được chủ thể mang
  khoá theo chính id của nó; các dòng trùng khoá — tức các lần nhắc — gộp làm một, giữ dòng mới nhất kèm
  `remindCount`; bảng bật tắt giữ nguyên.

Đổi đường đọc và ghi. Co, ở lần phát hành sau: bỏ tám cột tham chiếu và `GET /notifications/unread`. Số
dòng trước và sau mỗi bước ghi vào `docs/measurements/notifications.md`.

**Phép thử bắt buộc.** E2e chạy như CI (§4.6), trong `test/notice-*.e2e-spec.ts`:

- Hai tài khoản `HR` với một đơn không có quản lý: cả hai được báo, *Cần xử lý* mỗi người tăng 1. A
  duyệt thì dòng của B thành *Đã được A duyệt*, đã đọc, *Cần xử lý* về 0, và ổ cắm của B nhận
  `op: "item"`; B duyệt sau nhận `409`; người gửi nhận đúng một `REQUEST_DECIDED`.
- A và B quyết cùng lúc: một `2xx`, một `409`, việc đóng một lần, không có tin quyết trùng.
- Người gửi rút thì việc `WITHDRAWN`. Tái cơ cấu thì người duyệt cũ `MOVED`, người mới được báo, và lần
  nhắc sau tới người mới. HR quyết thay quản lý thì dòng của quản lý đóng theo.
- Mỗi hàng đợi chạy trọn đầu–cuối: tạm ứng hai bước, giấy xác nhận, đổi thông tin, khiếu nại khoá theo
  chính id của nó, người phụ thuộc.
- Phạm vi: mọi người nhận mở được bản ghi đích (`200`); quản lý không bao giờ nhận loại về lương; người
  ngoài nhận `404` ở `/notifications/items/:key`; HR bị hạ vai thấy dòng cũ ở dạng `hidden`; tập người
  nhận bằng đúng tập người thấy việc ấy trong hộp, cho mọi hàng đợi và mọi vai trong seed; người đứng
  thay vai `EMPLOYEE` không thấy, không được báo; người xin hộ một đổi thông tin không nằm trong nhóm.
- Lượt đối soát chạy sau mọi bộ e2e khác đóng 0 việc; một việc mà dòng nghiệp vụ đổi ngoài đường ghi
  thì đóng đúng một lần.
- Đã đọc độc lập theo người, và mọi số đếm khớp danh sách của đúng bộ lọc ấy.
- Lượt quét chạy hai lần, chạy song song, chạy sau một ngày lỡ: mỗi mốc nói đúng một lần; điều kiện mất
  đi thì việc đóng.
- Tắt kênh trong ứng dụng vẫn ghi một dòng đã cất và không đẩy.
- Chốt một kỳ 5.000 phiếu không chờ đẩy — thời gian trước và sau ghi lại.
- Thân tin đẩy đi qua một schema không có chỗ cho tên hay tiền.
- Đăng xuất gỡ đăng ký của máy ấy; khoá tài khoản hay nghỉ việc gỡ mọi đăng ký.
- Lượt dọn giữ mọi việc đang mở. Đổ dữ liệu chạy được trên một bộ dữ liệu hình dạng cũ.
- Chấm công: lượt dựng đêm mở đúng một việc mỗi người–ngày lệch và không mở gì cho ngày sạch; sửa ngày
  hay một đơn giải trình được duyệt đóng nó; dựng lại hai lần không mở thêm; đẩy lệch công gom về tối đa
  một tin mỗi người mỗi ngày và theo đúng mặc định của từng mã; tổng hợp của quản lý chỉ đếm cây của
  họ, của bàn nhân sự đếm cả công ty; `DAY_CORRECTED` tới người ấy khi HR sửa và không tới khi chính đơn
  đã duyệt của họ đổi ngày; `SHIFT_CHANGED` chỉ cho ngày từ hôm nay trở đi và có gom; `PUNCH_RECORDED`
  không bao giờ ghi dòng `Notification` và chỉ đẩy khi đã bật; loạt giả mạo mở một lần và tự đóng sau
  khoảng yên.

#### 9.21.5 Màn nào lên điện thoại, màn nào không — nói thẳng

Trả lời "tất cả" là câu trả lời dễ và sai. Một màn chốt kỳ lương cho ba mươi nghìn người, hay
một màn nhập hàng loạt, hay một màn tái cơ cấu tổ chức — nhồi chúng vào màn hẹp không làm chúng
dễ tiếp cận hơn, chỉ làm chúng **nguy hiểm hơn**.

| Nhóm màn | Điện thoại |
|---|---|
| Mọi thứ của `EMPLOYEE`: trang của tôi, công, đơn từ, lương, lịch ca | **ưu tiên màn hẹp** — thiết kế cho điện thoại trước |
| `MANAGER`: hộp chờ duyệt, nhóm của tôi, lịch nghỉ nhóm | **ưu tiên màn hẹp** |
| HR tra cứu: danh bạ, hồ sơ một người, cây tổ chức | dùng được, nhưng thiết kế cho màn rộng trước |
| HR thao tác nặng: chốt lương, nhập hàng loạt, tái cơ cấu, sửa bảng công | **chỉ màn rộng** — và nói rõ điều đó thay vì để nó vỡ âm thầm |

Luật rút ra: **màn nào hỏng được dữ liệu ở quy mô lớn thì không nằm cách một ngón tay cái.**

`Tài liệu của tôi` thuộc nhóm đầu: người lao động phải tới được nó từ điện thoại — từ tấm *Thêm*
của thanh tab và từ mục *Việc cần làm* trên trang của tôi — vì ký nhận là việc của chính họ.

#### 9.21.6 Cài lên màn hình chính thì phải trông như một ứng dụng

Người lao động mở hệ từ biểu tượng trên màn hình chính nhiều hơn từ trình duyệt. Mở ra mà thấy
thanh trạng thái trắng giữa giao diện tối, nút bấm nằm đè lên vạch home, và trang nhảy cục mỗi
lần chuyển là thứ khiến người ta coi nó là một trang web tạm bợ. Những gì phải có:

| Chỗ | Luật |
|---|---|
| Manifest | có `id`; `start_url` là `/`, và `/` đưa thẳng mỗi vai về trang chủ của nó; `theme_color` và `background_color` là màu nền `kumo-canvas`, không phải xanh; `shortcuts` tới xin nghỉ, phiếu lương, lịch ca; không khoá chiều xoay, để máy tính bảng xoay được |
| Mở app | **không có khung hình trắng nào**: logo của hệ (màn khởi động Android), rồi khung app vẽ skeleton, rồi nội dung — như một app cài từ cửa hàng. `/` chuyển tới trang chủ **ngay ở server**, không đợi JS và phiên: cookie `home` chỉ giữ đường dẫn trang chủ máy ấy mở lần trước, ghi mỗi lần có phiên, xoá khi đăng xuất; nó là gợi ý để vẽ, quyền vẫn do token, và vai đổi thì trang tự đưa về trang chủ đúng. Khung chờ chọn kiểu điện thoại hay máy tính bằng CSS, vì server không biết màn rộng hẹp: từ khung hình đầu đã đúng thanh trên, thanh tab đáy hay thanh bên, cùng kích thước bản thật, nên lúc phiên mở xong chỉ phần nội dung đổi. Chưa có cookie thì `/` vẽ logo giữa màn trong lúc mở lại phiên |
| Thanh trạng thái | iPhone: `default` — iOS tô thanh ấy trắng khi sáng, đen khi tối, chữ luôn đọc được; `black-translucent` cho trang vẽ tràn lên nhưng chữ trạng thái **luôn trắng**, nên trên nền sáng giờ và pin biến mất. Thanh trên vẫn đệm `env(safe-area-inset-top)` cho máy nào vẽ tràn |
| Vùng an toàn | thanh tab, thanh nút đáy **và tấm trượt** đều đệm `env(safe-area-inset-bottom)`, nút cuối không bao giờ nằm trên vạch home |
| Bàn phím | viewport khai `interactive-widget=resizes-content`; ô đang gõ cuộn vào giữa phần còn nhìn thấy; thanh tab ẩn trong lúc gõ |
| Chiều cao | `100svh` / `100dvh`, không `100vh` — thanh địa chỉ co giãn không được làm trang nhảy |
| Chạm | tắt vệt sáng khi chạm, tắt cuộn nảy của khung, chữ không tự phóng khi xoay |
| Quay lại app | app ẩn quá 60 s thì lúc hiện lại hỏi lại mọi query đang mở — ổ cắm không phải lúc nào cũng kịp nối |
| Cài đặt trên iPhone | chưa cài thì màn thông báo nói cách *Thêm vào màn hình chính*, vì iOS chỉ cho thông báo đẩy khi app đã cài |
| Cài đặt trên Android | cài **app Android** (§9.21.7), không cài PWA: trang đăng nhập mở bằng trình duyệt Android có nút *Tải app Android*, và không nhắc *Thêm vào màn hình chính* |
| Thông báo đẩy | tiêu đề là tên hệ; biểu tượng nhỏ là bản một màu `badge.png`; chạm vào thì mở lại cửa sổ đang có, không mở thêm cửa sổ mới |
| Trang lỗi | một trang lỗi của chính hệ, bằng tiếng của người dùng, có nút thử lại và nút về trang chủ — không phải trang lỗi trắng tiếng Anh của Next |

**Chuyển động là một hệ, không phải hiệu ứng rải rác.** Mọi chuyển động dùng đường cong của Kumo
`cubic-bezier(.32,.72,0,1)`, và ba nhịp:

| Nhịp | Dùng cho |
|---|---|
| 120 ms | nhấn và rê: nút co nhẹ khi chạm, hàng sáng lên khi rê |
| 200 ms | đổi tab, thêm hoặc bớt một dòng — dòng vừa duyệt mờ đi rồi khép lại để danh sách không nhảy; skeleton mờ dần thành nội dung |
| 250 ms | chuyển trang bằng View Transitions, chỉ vùng nội dung động, khung đứng yên: máy tính mờ chéo; điện thoại đi sâu thì trượt 24 px kèm mờ, quay lại thì trượt ngược; đổi tab đáy chỉ mờ chéo |

Mở một tin — từ chuông, trang thông báo hay thông báo đẩy — thì trang đích hiện ngay, không chuyển
động: đích của tin thường mở sẵn một tấm trượt, mà tấm mở giữa lúc vùng nội dung đang chuyển thì bị
nhóm của vùng ấy vẽ đè lên. Tấm trượt giữ nhịp 450 ms và cử chỉ vuốt đóng của chính Kumo. Người dùng
bật *giảm chuyển động* thì mọi thứ trên đây tắt, kể cả cuộn mượt.

#### 9.21.7 Trên Android, hệ là một app thật bọc đúng trang web

Chrome không cho một PWA đã cài vẽ ra sau thanh trạng thái và thanh điều hướng: hai dải ấy Chrome
tự tô bằng màu ghi lúc cài, lóe khác màu mỗi lần mở hay chuyển app, và trên nhiều máy thanh dưới
vẫn đen dù manifest khai đúng (đo 25/09 trên điện thoại thật của chủ repo). Việc sửa nằm phía
Chromium và chưa phát hành, nên trên Android hệ đi bằng một **app Android thật** kiểu Trusted Web
Activity: một vỏ mở `app.<domain>` trong Chrome, tự đặt màu thanh trạng thái, thanh điều hướng,
vạch ngăn và màn khởi động bằng đúng `kumo-canvas` (sáng `#fbfbfb`, tối `#030303`).

- **Web vẫn là một.** Vỏ không mang code nghiệp vụ nào; mọi thay đổi của web tới app như tới trình
  duyệt. Chỉ đổi tên, icon, màu hay domain mới phải dựng lại APK.
- **Một nguồn thật:** `android/twa-manifest.json` (package `vn.io.cckiosk.nhanluc`). Project Gradle
  là thứ Bubblewrap sinh ra từ nó mỗi lần dựng, nên không nằm trong git.
- **Domain chứng nhận app.** `frontend/public/.well-known/assetlinks.json` mang dấu SHA-256 của khoá
  ký; thiếu nó thì Chrome hiện thanh địa chỉ trong app và app thành một tab trình duyệt.
- **Khoá ký là bí mật như `age.key`.** Keystore và mật khẩu nằm ngoài git, ở máy người dựng, kèm một
  bản sao lưu do chủ repo giữ: mất khoá là không phát được bản cập nhật cho app đã cài.
- **Phát hành qua GitHub Releases của repo.** Trang đăng nhập link tới `NEXT_PUBLIC_ANDROID_APK_URL`,
  mặc định là tệp của bản phát hành mới nhất; một đường link cố định nên nút không phải sửa theo từng
  bản. Dấu của firmware và model nằm cùng chỗ nhưng không bao giờ được gắn *Latest* (§7.7), nên bản
  mới nhất luôn là bản app.
- **iPhone vẫn là PWA** (§9.21.6), vì iOS không cài APK; manifest và service worker vì thế vẫn giữ,
  và chính app Android cũng dùng chúng cho thông báo đẩy và lúc mất mạng.

### 9.22 Dữ liệu: cái gì mất được, cái gì không

Mọi phần trên đây đều giả định dữ liệu còn đó. Mục này nói cái gì giữ nó còn đó.

#### 9.22.1 Phân loại theo khả năng dựng lại, không theo độ quan trọng

Hỏi "cái nào quan trọng" thì câu trả lời luôn là "tất cả". Hỏi **"mất rồi có dựng lại được
không"** thì ra được thứ tự hành động.

| Loại | Ví dụ | Mất thì sao | Bảo vệ |
|---|---|---|---|
| **Không dựng lại được** | lượt chấm công, đơn đã duyệt, phiếu lương đã phát, nhật ký kiểm toán | mất vĩnh viễn, và là tranh chấp lao động | sao lưu + WAL, kiểm phục hồi định kỳ |
| **Dựng lại được nhưng đắt** | hồ sơ nhân sự, cây tổ chức, hợp đồng | nhập lại từ giấy, hàng tuần công | sao lưu hằng ngày |
| **Dựng lại được** | bảng ngày công, số liệu báo cáo, nội dung đệm | chạy lại job là có | không cần sao lưu riêng |
| **Không được phép giữ lâu** | mẫu khuôn mặt của người đã nghỉ | rủi ro pháp lý khi **còn**, không phải khi mất | xoá thật (§9.19) |

Dòng cuối là dòng ngược đời và là dòng dễ quên nhất: với dữ liệu sinh trắc, **giữ lại mới là
lỗi**. Sao lưu cũng phải tôn trọng điều đó — một bản sao lưu ba năm tuổi chứa embedding của
người đã nghỉ vẫn là dữ liệu nhạy cảm đang được lưu trữ.

#### 9.22.2 Sao lưu: ba câu hỏi phải trả lời bằng số

Một lịch sao lưu không nói lên điều gì. Ba con số mới nói:

- **RPO — chấp nhận mất bao nhiêu?** Với lượt chấm công và phiếu lương, câu trả lời là **gần
  bằng không**, nên chỉ sao lưu mỗi đêm là không đủ: cần **bản gốc vật lý cộng WAL liên tục** để
  phục hồi tới một thời điểm bất kỳ. Con số thiết kế: **tối đa 5 phút** (`archive_timeout`) trong
  `BIOMETRIC_KEEP_DAYS` ngày gần nhất, **tối đa một ngày** từ đó tới `BACKUP_KEEP_DAYS` (§4.8
  luật 1). Kiosk giữ một lượt chấm công tới khi máy chủ xác nhận, nên thứ mất trong 5 phút ấy
  là những lượt **đã** được xác nhận.
- **RTO — chấp nhận dừng bao lâu?** Kiosk vẫn chấm công được khi server chết (hàng đợi offline
  của §6.2.6), nên áp lực thấp hơn vẻ ngoài. Nhưng ngày trả lương thì khác hẳn.
- **Phục hồi mất bao lâu thật?** Con số duy nhất có giá trị là con số **đã bấm giờ trên một
  lần phục hồi thật**. Một bản sao lưu chưa từng phục hồi thử là một giả định, không phải một
  bản sao lưu.

**Kiểm phục hồi định kỳ là một task, không phải một lời hứa.** Dựng lại từ bản sao lưu vào một
cơ sở dữ liệu tạm, đếm số dòng của các bảng không dựng lại được, và ghi thời gian. Không có
bước này thì cả mục 9.22 chỉ là văn.

**Khoá giải mã không nằm trên máy chủ.** VPS chỉ giữ khoá công khai (`AGE_RECIPIENT`) để mã hoá;
khoá riêng nằm ở máy chủ repo. Chiếm được VPS vì thế không đọc được bản sao lưu nào, kể cả bản
chứa sinh trắc. Cái giá là **kiểm phục hồi không còn chạy trên VPS**: `restore-drill.sh` chạy từ
máy giữ khoá và làm hai lượt, cả hai dựng vào một Postgres tạm ở máy ấy:

1. **Tua**: kéo bản gốc vật lý mới nhất, đọc segment bắt đầu trong `backup_label`, kéo mọi WAL
   từ segment ấy trở đi, dựng ở chế độ standby, chờ tới khi phát lại đứng yên. Báo **giao dịch
   cuối được phát lại lúc nào** và **segment mới nhất trong kho lúc nào** — hiệu hai mốc ấy là
   phần sẽ mất nếu máy chủ chết đúng lúc kéo về. Hỏng khi phát lại dừng trước segment mới nhất
   (chuỗi có lỗ) hoặc khi sau bản gốc không có segment nào (đường WAL chết); lượt logic vẫn chạy
   để báo cáo đủ, rồi mới thoát 1.
2. **Logic**: kéo bản logic chính mới nhất, dựng, đếm dòng từng bảng, bấm giờ, và thoát 1 nếu
   nó mang `FaceTemplate`.

Mặc định hai lượt kéo từ VPS qua SSH. `--offsite` kéo từ bucket ngoài máy bằng token chỉ đọc
(`OFFSITE_ENV_FILE`, mặc định `~/.config/cckiosk/offsite.env`) qua một container `rclone`, nên máy
giữ khoá không phải cài gì thêm. Tên cơ sở dữ liệu đọc từ tên file của bản gốc; role chủ lấy
`DRILL_OWNER`, mặc định trùng tên ấy.

Nhịp hằng tuần vì vậy là việc của người, ghi trong TASKS, không phải một dòng cron; mỗi tháng ít
nhất một lượt trong đó chạy `--offsite`. Việc máy làm
được thì máy làm: mỗi đêm một lần thử đầu-cuối đường WAL, và mỗi 15 phút một lượt hỏi của `api`
(§4.8 luật 5).

**Sao lưu phải mã hoá và phải để ngoài máy chủ đang chạy.** Sao lưu nằm cùng ổ với dữ liệu gốc
bảo vệ được đúng một tình huống: xoá nhầm. Nó không bảo vệ được hỏng ổ, không bảo vệ được mã
độc tống tiền, và không bảo vệ được xoá nhầm cả máy. Bản ngoài máy và luật khoá chống xoá của nó
ở §4.8 luật 3.

#### 9.22.3 Di trú lược đồ: không bao giờ phá và dựng trong cùng một lần

Bài học vừa gặp khi chuyển `Employee.department` từ chuỗi sang khoá ngoại: cách an toàn là
**nở rồi mới co**, ba nhịp và **không dồn vào một lần phát hành**:

1. **Nở** — thêm cột mới, để cột cũ nguyên. Bản cũ của ứng dụng vẫn chạy.
2. **Đổ dữ liệu** — chuyển sang cột mới, kiểm đếm đủ.
3. **Co** — bỏ cột cũ, ở lần phát hành sau, khi đã chắc không còn ai đọc nó.

Gộp ba nhịp vào một migration thì lúc quay lui không còn đường: cột cũ đã mất.

**Ba luật kèm theo.**

- **Đổi dữ liệu tách khỏi đổi lược đồ.** Một `UPDATE` trên năm triệu dòng khoá bảng đủ lâu để
  API hết giờ. Đổ dữ liệu đi theo lô, chạy được lại, và ngoài giờ cao điểm.

  `tools/backfill.py` là chỗ luật này sống. Mỗi lô là **một giao dịch riêng**, nên không có lúc
  nào bảng bị giữ lâu hơn một lô; giữa hai lô có một quãng nghỉ khai bằng tham số, để lượt ghi
  của kiosk chen vào được.

  **Điều kiện `--where` phải tự co lại, và đó là toàn bộ cơ chế chạy-lại-được.** Không có con
  trỏ nào được lưu ở đâu cả: vị từ chọn đúng những dòng **chưa xong**, và mệnh đề `--set` làm
  chúng thôi khớp. Dừng giữa chừng rồi chạy lại là tiếp tục, vì những dòng đã xong không còn
  được chọn nữa. Một con trỏ lưu ngoài là thứ sẽ lệch khỏi dữ liệu nó trỏ vào — mất file con
  trỏ thì phải chạy lại từ đầu, mà chạy lại từ đầu là đúng thứ cơ chế này tránh.

  **Vì thế công cụ phải chứng minh vị từ co lại, không phải tin.** Sau mỗi lô nó đếm lại số
  dòng còn khớp; số ấy không giảm nghĩa là `--set` không làm dòng thôi khớp, và một vòng lặp
  vô hạn ghi đè cùng một triệu dòng thì im lặng hơn hẳn một lỗi. Gặp vậy thì **dừng và nói ra**,
  không chạy tiếp.

  **Chạy khô là mặc định**, như `retention.sh`: in ra số dòng khớp, số lô, và kế hoạch của một
  lô, rồi không ghi gì.
- **Sửa một migration đã chạy là chuyện không làm.** Sai thì thêm migration mới. Đây cũng là lý
  do không được lấy `migrate reset` làm cách sửa lỗi: xoá cả cơ sở dữ liệu để sửa một ô là đổi
  một lỗi nhỏ lấy mất toàn bộ dữ liệu không dựng lại được.
- **Migration chạy trên bản sao trước khi chạy trên bản thật**, và bấm giờ ở đó.

#### 9.22.3b Chia mảnh: `AttendanceDay` chia được, `AttendanceRecord` thì không

Hai bảng lớn nhất, và chúng **không cùng một câu trả lời** — khác biệt nằm ở khoá duy nhất.

**`AttendanceDay` chia theo tháng, không vướng gì.** Khoá duy nhất của nó là
`(employeeId, date)`, mà `date` **chính là khoá chia mảnh**, nên Postgres chấp nhận thẳng. Đây
cũng là bảng đáng chia nhất: bảng lương và mọi báo cáo đọc nó theo khoảng ngày, nên cắt mảnh là
cắt luôn phần lớn công việc quét.

**`AttendanceRecord` thì chia sẽ làm yếu chống trùng, nên dừng lại và hỏi.** Khoá của nó là
`(deviceId, localId)` — **toàn cục, không có ngày trong đó** — và đó là thứ giữ cơ chế giao ít
nhất một lần ở §6.2.6: kiosk gửi lại bản ghi chưa được ack, máy chủ nhận ra bản trùng bằng đúng
cặp ấy. Postgres đòi **mọi khoá duy nhất trên bảng chia mảnh phải chứa khoá chia mảnh**, nên
chia theo `ts` buộc khoá thành `(deviceId, localId, ts)`.

Cặp ba ấy *có vẻ* vẫn chống trùng được, vì bản gửi lại mang đúng `ts` cũ. Nhưng nó chỉ đúng
chừng nào **không ai từng sửa `ts` sau khi nhận** — và §6.2.5 để ngỏ đúng chuyện đó: bản ghi có
`clockUnsynced` là bản ghi có đồng hồ sai, và một ngày nào đó sẽ có người muốn hiệu chỉnh nó.
Hiệu chỉnh xong, bản gửi lại rơi vào mảnh khác và **trùng lặp âm thầm** — thành một lượt chấm
công thừa, rồi thành tiền.

Nên đây là **quyết định phải hỏi trước, không phải tối ưu hoá được tự làm** (§1.2). Ba đường đi
và cái giá của từng đường:

| Đường | Được gì | Mất gì |
|---|---|---|
| Không chia, chỉ đánh chỉ mục theo `ts` | giữ nguyên chống trùng | bảng lớn dần vô hạn, xoá theo hạn lưu là `DELETE` hàng triệu dòng |
| Chia theo `ts`, khoá `(deviceId, localId, ts)` | cắt mảnh, xoá bằng `DROP` | chống trùng gãy nếu `ts` từng bị sửa |
| Chia theo `ts`, thêm bảng chống trùng riêng không chia | giữ cả hai | bảng chống trùng lớn đúng bằng bảng gốc, chỉ nhẹ hơn về bề rộng |

**Chốt: đường thứ nhất — không chia `AttendanceRecord`, chỉ đánh chỉ mục theo `ts`.**

Ba lý do, theo thứ tự quan trọng.

Thứ nhất, hai đường còn lại đều đem **rủi ro tiền** đổi lấy **tiện lợi vận hành**, và đó là sai
hướng. Chống trùng hỏng không kêu: nó không đổ lỗi, không ghi log, nó chỉ đẻ thêm một lượt chấm
công, rồi lượt ấy thành một ngày công, rồi thành một dòng trên phiếu lương. Còn bảng phình to
thì kêu ngay, kêu sớm, và có nhiều cách chữa.

Thứ hai, bảng mà bảng lương thật sự đọc là `AttendanceDay`, và **nó đã chia mảnh rồi**.
`AttendanceRecord` là bản ghi thô: một tháng của toàn công ty truy vấn đúng một mảnh
`AttendanceDay`, không ai phải quét bảng thô để tính lương. Cái giá của việc không chia bảng thô
vì thế nhỏ hơn nhiều so với vẻ ngoài của nó.

Thứ ba, chưa có số đo nào nói bảng thô đang gây đau. Quyết định đổi khoá duy nhất của một bảng
đang giữ đúng dữ liệu tiền lương cần một bảng đo đứng sau, không phải một linh cảm về quy mô.

**Điều kiện mở lại quyết định này**, ghi rõ để lần sau không phải bàn từ đầu: khi `DELETE` theo
hạn lưu trên `AttendanceRecord` vượt cửa sổ bảo trì, **hoặc** khi có người thật sự dựng đường
hiệu chỉnh `ts` cho bản ghi `clockUnsynced` (§6.2.5). Vế thứ hai quan trọng hơn vế thứ nhất:
ngày nào `ts` còn bất biến sau khi nhận thì đường thứ hai vẫn còn khả thi, mất vế ấy là mất luôn
lựa chọn.

#### 9.22.3c Nở rồi co, và một công cụ giữ luật thay cho trí nhớ

Mọi migration phá huỷ chia làm **hai lần phát hành**: lần này **thêm** cột hoặc bảng mới và đổ
dữ liệu sang; lần sau mới **bỏ** cái cũ đi. Giữa hai lần ấy, bản cũ của ứng dụng vẫn chạy được
trên lược đồ mới — và đó là toàn bộ lý do: quay lui một bản phát hành không được biến thành mất
dữ liệu.

Luật này chết nếu chỉ nằm trong tài liệu, vì người viết migration lúc hai giờ sáng không đọc
tài liệu. Nên `tools/check_migrations.py` đọc từng file migration và **fail khi một câu lệnh phá
huỷ đứng một mình**:

| Câu lệnh | Cần gì để được đi qua |
|---|---|
| `DROP TABLE` · `DROP COLUMN` | một dòng chú thích ngay trên nó nói rõ bản nào đã đổ dữ liệu sang, dạng `-- contract of <tên migration>` |
| `ALTER COLUMN ... TYPE` | chú thích `-- widening`, và kiểu mới phải rộng hơn kiểu cũ |
| `ALTER COLUMN ... SET NOT NULL` | chú thích `-- backfilled by <tên migration>` |
| `DROP CONSTRAINT` | chú thích `-- replaced by <tên>` |
| `DROP INDEX` | chú thích `-- replaced by <tên>`; xét từ các migration ngày 01/10/2026 trở đi |
| `TRUNCATE` | không bao giờ; không có chú thích nào cho qua |

Một `DROP` có chú thích vẫn là một `DROP` — công cụ không ngăn được người cố tình. Nó ngăn được
thứ hay xảy ra hơn nhiều: **bỏ quên**, tức viết `DROP COLUMN` trong cùng lần phát hành với lệnh
thêm cột, vì lúc ấy nó trông hoàn toàn hợp lý.

`DROP INDEX` vào bảng vì một lý do khác: Prisma không biểu diễn được chỉ mục trên biểu thức hay
chỉ mục một phần, nên `prisma migrate dev` so lược đồ với cơ sở dữ liệu rồi **tự sinh lệnh xoá**
mọi chỉ mục như thế. Đã xảy ra: `20260920040000_requests` xoá cả hai chỉ mục ba chữ của tên và mã
một ngày sau khi `20260920030000_employee_search` dựng chúng, và từ đó ô tìm quét cả bảng. Bản tự
sinh không bao giờ có chú thích, nên luật này bắt được nó. Các migration trước 01/10/2026 đã chạy
ở mọi nơi, sửa chúng là đổi checksum Prisma giữ, nên chúng không bị xét lại.

#### 9.22.4 Ràng buộc đặt ở cơ sở dữ liệu, không chỉ ở tầng ứng dụng

Phép kiểm trong code chỉ đúng khi **mọi** đường ghi đều đi qua nó, mà không bao giờ đủ: còn
migration, còn script sửa tay, còn hai request chạy song song. Nên những thứ sau nằm ở tầng dữ
liệu:

- khoá ngoại thật, không phải "id trỏ tới" bằng niềm tin;
- `unique(deviceId, localId)` chống trùng chấm công — đã có từ §4.3;
- ràng buộc loại trừ chặn đơn nghỉ chồng ngày (§9.5), vì hai request song song thì phép kiểm
  trong code cho qua cả hai;
- `CHECK` cho thứ không bao giờ được âm: số ngày phép, số tiền trên dòng phiếu lương.

#### 9.22.5 Nhìn thấy truy vấn chậm trước khi người dùng thấy

Ở ba mươi nghìn nhân viên, một truy vấn thiếu chỉ mục không hỏng ngay — nó **chậm dần** cho tới
ngày không ai chịu nổi, và lúc đó không ai nhớ đã thêm gì.

- Bật `pg_stat_statements` và xem bảng xếp hạng theo **tổng thời gian**, không theo thời gian
  trung bình: một truy vấn 20 ms chạy một triệu lần tốn hơn một truy vấn 2 giây chạy mười lần.
- Ghi nhật ký mọi câu vượt ngưỡng, kèm tham số.
- Mỗi truy vấn mới trên bảng lớn phải **xem `EXPLAIN` một lần** trước khi lên, và nếu nó quét
  toàn bảng thì hoặc có chỉ mục hoặc có lý do ghi lại. `tools/check_plans.py` giữ luật này:
  danh sách truy vấn cùng lý do miễn trừ nằm trong chính file ấy, nên thêm một miễn trừ là một
  dòng trong diff có người đọc, không phải một quyết định trong đầu ai đó.

  **Công cụ này phải biết khi nào nó không đủ tư cách phán.** `EXPLAIN` trên một bảng bảy dòng
  luôn chọn quét tuần tự, và điều đó **không nói gì** về việc thiếu chỉ mục — gọi nó là lỗi thì
  ba ngày sau không ai còn chạy công cụ nữa. Nên mỗi bảng có một **sàn số dòng**: dưới sàn thì
  in ra *chưa đủ dữ liệu để kết luận* và không fail; trên sàn thì một lượt quét tuần tự không
  có lý do ghi lại là fail. Cùng tinh thần 🔬 của CLAUDE.md §8 luật 10: không trình bày một phỏng
  đoán như một số đo.
- Theo dõi **kích thước bảng và độ phình** theo tuần. Bảng lượt chấm công lớn nhanh nhất; nó cố ý
  không chia mảnh (§9.22.3b), và số đo này là thứ mở lại quyết định ấy.

  **Một con số hôm nay không nói gì; hai con số cách nhau một tuần mới nói.** Nên
  `table-growth.sh` không in ra một bản chụp rồi thôi — nó **ghi mỗi lượt xuống một dòng** và
  so với lượt trước. Câu phải trả lời được là "bảng này tuần rồi to thêm bao nhiêu", và câu ấy
  chỉ có nghĩa khi có lịch sử.

  **Các dòng ấy nằm ở schema `ops`, không nằm chung với dữ liệu nghiệp vụ.** Prisma sở hữu
  `public` và mỗi lượt `migrate diff` sẽ đòi xoá bất cứ bảng nào nó không khai; một bảng vận
  hành đặt ở đó là một bảng chờ bị `DROP` trong migration kế tiếp. Schema riêng thì bộ sinh
  không nhìn thấy, và không ai phải nhớ né nó.

  **Độ phình đo bằng `n_dead_tup` chứ không bằng `pgstattuple`.** Phép đo chính xác phải quét
  cả bảng và cần một extension; con số autovacuum vốn đã cập nhật thì miễn phí, có sẵn, và đủ
  để trả lời câu duy nhất người ta hỏi: có phải vacuum đang không theo kịp không.

#### 9.22.6 Kết nối và bản sao đọc

Mỗi tiến trình Node giữ một bể kết nối, mà Postgres tính mỗi kết nối là một tiến trình. Nhân
lên vài bản chạy là chạm trần trước khi chạm giới hạn CPU. Nên khi vượt một bản chạy, **đặt
PgBouncer ở giữa** ở chế độ transaction.

**Bản chạy thứ hai phải đổi ba thứ ở đường nghe kiosk.** `api` nghe broker bằng một phiên bền với
`clientId` cố định và khoá "một cửa, một người gửi" nằm trong tiến trình (§7.5, §9.23). Hai bản
chạy cùng `clientId` sẽ giật phiên của nhau; nên mỗi bản cần `clientId` riêng, đăng ký qua một
nhóm `$share`, và khoá theo cửa phải chuyển sang khoá xuyên tiến trình (advisory lock của Postgres).

**Báo cáo nặng đọc từ bản sao, không đọc từ bản chính.** Một lượt gộp toàn công ty không được
phép làm chậm lượt ghi của kiosk đang chấm công. Kèm theo một luật: bản sao có **độ trễ**, nên
thứ vừa ghi xong mà đọc ngay thì đọc ở bản chính — phiếu lương vừa phát là ví dụ.

#### 9.22.7 Giữ bao lâu, và xoá thế nào

Giữ mãi mọi thứ vừa tốn vừa là rủi ro. Nhưng dữ liệu lao động có thời hiệu pháp lý, nên **mặc
định là giữ**, và chỉ dọn thứ có lý do dọn:

| Dữ liệu | Giữ | Vì sao |
|---|---|---|
| Lượt chấm công, phiếu lương, hợp đồng | **giữ lâu dài** | thời hiệu tranh chấp lao động và nghĩa vụ lưu trữ |
| Nhật ký sự kiện thiết bị | vài tháng | chỉ dùng để chẩn đoán |
| Bảng ngày công | dựng lại được, nhưng giữ vì nó là đầu vào bảng lương đã chốt | |
| Mẫu khuôn mặt của người đã nghỉ | **xoá ngay** | §9.19 — giữ mới là lỗi |
| Nhật ký truy cập dữ liệu nhạy cảm | giữ lâu hơn dữ liệu nó mô tả | nó là bằng chứng cho chính việc xoá |
| Thông báo | `NOTICE_KEEP_DAYS` ngày, mặc định 180, kể từ lúc đọc hay lúc việc của nó đóng; việc đang mở và các dòng của nó giữ tới khi đóng | chuông là chỗ xem lại, không phải sổ: sổ là bảng nghiệp vụ và nhật ký kiểm toán (§9.21.4). Dọn mỗi đêm theo lô |

**Xoá ở bảng chính mà quên bản sao lưu là chưa xoá.** Một lệnh xoá chạy hôm nay không chạm được
vào cái file `pg_dump` viết tháng trước, nên **bản sao lưu là chỗ trú cuối cùng của dữ liệu lẽ
ra đã biến mất** — và là chỗ không ai nghĩ tới khi trả lời một yêu cầu xoá.

Nên **bản dump tách làm hai**, theo đúng bảng phân loại trên:

| File | Chứa gì | Giữ |
|---|---|---|
| `<db>-<stamp>.dump.age` | mọi thứ **trừ** `FaceTemplate` | dài, theo thời hiệu lao động |
| `<db>-<stamp>.biometric.dump.age` | **chỉ** `FaceTemplate` | `BIOMETRIC_KEEP_DAYS`, mặc định 7 |
| `<db>-<stamp>.base.tar.zst.age`, `wal/*` | **cả cụm**, gồm `FaceTemplate` — bản sao vật lý không tách bảng được | `BIOMETRIC_KEEP_DAYS` |

Điều này biến một lời hứa mơ hồ thành **một con số viết được vào thông báo quyền riêng tư**:
một mẫu bị xoá hôm nay biến mất khỏi **mọi** bản sao lưu trong vòng `BIOMETRIC_KEEP_DAYS` ngày.
"Mọi" gồm cả bản ngoài máy: bucket xoá ba chuỗi mang mẫu sớm hơn một ngày để bù độ trễ của chính
nó (§4.8 luật 3).
Không phải "sớm nhất có thể". Chuỗi vật lý cho phép tua tới từng phút, nhưng chỉ trong đúng
cửa sổ ấy — đó là cái giá trả cho lời hứa.

**"Giữ N ngày" nghĩa là xoá trước khi file tròn N ngày tuổi.** `backup.sh` xoá một file khi nó
cũ hơn N ngày trừ một giờ, lúc chạy đêm. `find -mtime +N` thì làm khác hẳn: nó bỏ phần lẻ của
ngày, nên chỉ bắt file từ **N + 1** ngày tuổi, cộng một nhịp đêm thành gần N + 2 — một lời hứa 7
ngày bị giữ thành 9.

**Xoá một dòng chưa xoá byte của nó.** `DELETE` hay `UPDATE` để bản cũ lại thành tuple chết trong
trang; bảng nhỏ như `FaceTemplate` hiếm khi chạm ngưỡng autovacuum, và `VACUUM` thường chỉ đánh
dấu chỗ trống chứ không xoá byte. Bản gốc vật lý chép **nguyên trang**, nên thiếu bước dưới đây
thì mẫu đã xoá đi theo mọi bản gốc của những đêm sau, và lời hứa N ngày thành vô hạn. Sau mỗi
lần xoá hay thay mẫu — kể cả ghi đè một mẫu tại chỗ — `api` ghi lại bảng bằng
`VACUUM (FULL) "FaceTemplate"` ngay khi commit xong: bảng mới chỉ chứa dòng sống, file cũ bị gỡ,
và WAL từ lúc ấy chỉ mang trang mới. Lệnh chạy trên một kết nối riêng có `lock_timeout = 5s`:
khoá độc quyền xếp hàng sau một phiên đang đọc bảng (lượt `pg_dump` đêm chẳng hạn) thì mọi truy
vấn sau cũng xếp hàng sau nó, nên thà bỏ lượt ấy còn hơn treo cả bảng. `api` so file của bảng
trước và sau lệnh, vì một role không sở hữu bảng chỉ nhận cảnh báo chứ không nhận lỗi. `backup.sh`
ghi lại lần nữa trước bản gốc đêm, cùng giới hạn chờ, thử ba lần, phòng khi lượt của `api` hỏng.
Giữ khoá thì tính bằng mili giây, vì bảng chỉ vài MB 🔬.

**Cái giá là có thật và là cái giá đúng.** Phục hồi từ một bản cũ hơn bảy ngày thì fleet không
nhận ra ai cho tới khi mọi người ghi danh lại. Với dữ liệu sinh trắc thì đó là đánh đổi đúng
chiều: §9.22.1 xếp nó vào loại **rủi ro nằm ở việc còn, không nằm ở việc mất**.

**`BiometricConsent` ở lại bản chính, có chủ ý.** Nó là nhật ký, không phải mẫu; nó là **bằng
chứng rằng việc xoá đã xảy ra**, nên nó phải sống lâu hơn thứ nó mô tả — đúng dòng cuối bảng
trên.

**Và luật này phải có người kiểm, không thì nó là một comment.** Lượt diễn tập phục hồi dựng
bản chính rồi **đếm `FaceTemplate`**; khác 0 là hỏng. Ai gỡ mất cờ loại trừ sẽ biết ở lượt diễn tập
hằng tuần kế tiếp (E26-T14), chứ không biết vào ngày có người hỏi.

**Xoá theo lô và xoá được lại.** Dọn vài triệu dòng bằng một `DELETE` là khoá bảng và phình
WAL. Chia mảnh theo tháng rồi `DROP` một mảnh là tức thì (§9.9 luật 2) — đây là lý do thứ hai
để chia mảnh, ngoài tốc độ truy vấn.


### 9.23 Nhiều người, nhiều thiết bị, nhiều bản chạy

§9.22.4 nói ràng buộc phải nằm ở tầng dữ liệu. Mục này nói **vì sao** và **khi nào** phép kiểm
trong code là không đủ, vì ở quy mô này chuyện hai người bấm cùng lúc không phải ngoại lệ.

**Luật 1 — cái gì phải duy nhất thì ràng buộc phải ở cơ sở dữ liệu, không ở phép `if`.**
Tám người cùng thêm một mã nhân viên thì phép `if` trong code cho qua cả tám: mỗi tiến trình
đọc "chưa có" trước khi ai kịp ghi. Đo thật: tám request song song → **một 201, bảy 409, đúng
một dòng**, và thứ làm việc đó là `unique(code)` chứ không phải câu lệnh nào trong service.

**Luật 2 — đếm thì đếm trong câu lệnh, đừng đếm trong tiến trình.** `x = x + 1` viết bằng
JavaScript là đọc–sửa–ghi, và hai lượt song song mất một nhịp. Đo thật: mười lượt đăng ký đồng
thời xuống một kiosk chỉ đẩy `rosterVersion` **từ 4 lên 6**. Hậu quả không trừu tượng — phiên
bản danh sách là thứ heartbeat so để biết kiosk có thiếu ai không, nên mất nhịp nghĩa là
**người đã đăng ký trên máy chủ mà thiếu trên kiosk, còn heartbeat vẫn báo khớp**. Viết bằng
`SET x = x + 1` thì mười lượt ra đúng mười.

**Luật 3 — đổi trạng thái thì để chính câu lệnh ghi giành lấy trạng thái.** `if (đang rảnh)`
rồi mới `update` là hai bước, và giữa hai bước có người khác. Điều kiện phải nằm trong `WHERE`
của chính lệnh ghi, rồi **đếm số dòng đã đổi**: không dòng nào nghĩa là người khác giành trước.

**Luật 4 — một tiến trình Node không phải là một ổ khoá.** Node chạy một luồng nên hai request
tới cùng lúc thường bị xếp hàng, và một phép kiểm-rồi-ghi **trông như** an toàn khi thử trên
máy. Đo thật: hai mươi lượt cấp cùng một tài sản trên một bản chạy vẫn ra đúng một dòng — và
điều đó **không chứng minh gì cả**, vì §9.22.6 nói bản chạy thứ hai là câu trả lời bình thường
cho tải. Đã qua Traefik là không còn gì xếp hàng giúp nữa. Nên thử nghiệm đồng thời trên một
bản chạy chỉ dùng để **bắt lỗi**, không bao giờ dùng để **kết luận an toàn**.

**Luật 5 — một người có nhiều thiết bị, nên phiên là dòng chứ không phải ô.** Giữ đúng một
`refreshTokenHash` trên `User` thì một tài khoản chỉ đăng nhập được một chỗ. Tệ hơn là cách nó
hỏng: lượt gia hạn thứ hai không khớp ô, hệ coi là token bị đánh cắp và **xoá sạch phiên**, nên
đăng nhập điện thoại rồi laptop là **mất cả hai** trong một chu kỳ token. Đo thật lúc còn một ô:
A và B cùng đăng nhập đều 200, rồi cả hai lượt gia hạn đều **401**. Một lần đăng nhập thứ hai
bình thường không được phép trông giống một vụ trộm, mà với một ô duy nhất thì nó **không thể
trông khác** — cùng lý do §9.16 mục 11 bắt lịch sử tài sản là dòng.

`Session` vì thế giữ một dòng mỗi thiết bị, và token gia hạn mang **hai** thứ: `sid` chỉ dòng,
`jti` chỉ token mà dòng ấy còn nhận. Tách ra như vậy thì phát hiện dùng lại mới **khu trú được**
— lượt gia hạn cầm `jti` đã tiêu chỉ đóng đúng dòng của nó, các thiết bị khác chưa chứng tỏ điều
gì nên giữ nguyên phiên. Năm việc đóng **tất cả**: hồ sơ nghỉ việc đóng (§9.14), đổi mật khẩu,
tài khoản bị tắt, đổi vai, và đổi danh sách pháp nhân phụ trách của bàn giấy (§9.4). Đóng phiên chỉ giết refresh token, nên cùng lúc ấy `api` ghi mốc "vé cấp trước giờ này
là chết" của tài khoản vào Redis; `JwtStrategy` từ chối access token có `iat` sớm hơn mốc. Đăng
xuất một máy đóng đúng dòng của nó và ghi một mốc theo `sid` (`GUARD.sessionCut`): vé access
của phiên ấy chết ngay và ổ cắm của nó đóng lại, các máy khác giữ nguyên. `iat`
tính bằng giây, nên vé cấp **đúng giây của mốc** thì hỏi dòng phiên theo `sid`: phiên đã đóng là vé
chết, phiên mở sau mốc là vé sống. Coi cả giây ấy là chết thì người vừa đặt mật khẩu mà đăng nhập
ngay trong giây đó nhận về một vé 401. Thiếu mốc ấy thì người vừa bị hạ quyền vẫn dùng quyền cũ
thêm tối đa 15 phút, cả trên ổ cắm realtime.
Một lượt đăng nhập cũng là một lượt dọn: xoá dòng đã hết hạn hoặc đã đóng, rồi bỏ thiết bị lâu
nhất nếu tài khoản chạm trần `SESSIONS_PER_USER` — bảng phiên không được phép là bảng chỉ lớn
lên. Đo: điện thoại và laptop cùng gia hạn đều **200**; một lượt dùng lại trên điện
thoại giết đúng phiên điện thoại còn laptop vẫn **200**; đổi mật khẩu đưa số phiên sống về **0**;
mở quá trần thì số dòng dừng đúng ở trần.

**Luật 6 — thử đồng thời là một phép đo, và phải ghi số.** Mỗi chỗ nghi ngờ thì bắn N request
song song rồi đếm dòng trong cơ sở dữ liệu. Con số vào `docs/measurements/`, không vào trí nhớ.

**Luật 7 — một người, nhiều cửa: máy này nhận mặt thì máy kia phải thôi hỏi.** Người mới được
gán vào nhiều kiosk, và hợp đồng đã phân biệt sẵn `ASSIGN` ("chờ người này tới lấy mặt") với
`UPSERT` ("đây là mặt rồi"). Nên khi một cửa lấy được mặt, máy chủ phải **đẩy mẫu sang mọi cửa
còn lại cùng model và chuyển chúng sang `ENROLLED`** — để nguyên `ASSIGN` chính là thứ khiến cửa
thứ hai hỏi lại. Cửa chạy model khác không nhận được mẫu ấy và không mất bộ của model nó (§7.5).

Năm điều kèm theo, mỗi điều bịt một khe khác nhau:

- **Trong một model, phiên được nhận đầu tiên thắng, không so điểm.** Mẫu chụp tại kiosk luôn mang
  điểm 255, nên một phép so `quality` không bao giờ chọn được bản nào. Hai cửa cùng model cùng được
  giao một người thì phiên tới trước chuyển cặp sang `ENROLLED` và lan mẫu sang cửa kia; phiên của
  cửa kia tới sau gặp cặp đã `ENROLLED` ở phiên khác nên bị từ chối, và cửa ấy nhận lại đúng mẫu đã
  chốt (§7.5, lấy lại mẫu, bước 4). Kết quả phụ thuộc thứ tự tới, nhưng hai phiên đều hợp lệ như
  nhau, và mọi cửa cùng model kết thúc với **cùng một** bộ mẫu. Ca hay gặp nhất là hai cửa cùng chụp
  một người lúc mất mạng: mỗi cửa dùng ngay mặt nó chụp, và khi có mạng lại thì phiên tới trước thắng.
  Hai cửa khác model thì hai phiên vào hai bộ khác nhau và cả hai được giữ.
- **Báo cáo phải đến từ cửa đã được giao người ấy.** Máy chủ nhận dữ liệu sinh trắc thì không
  được chỉ dựa vào phép xác thực của broker: không có dòng `DeviceEnrollment` thì từ chối. Và chỉ
  dashboard đưa được một cặp vào `ASSIGNED` hay `RETAKE`, nên không cửa nào tự mở cho mình một
  phiên chụp: tin `RETAKE` từ kiosk không đổi trạng thái nào (§7.5).
- **Đường sửa chữa phải chạy được từ chính trạng thái cần sửa.** `resync` từng suy ra phiên
  bản bắt đầu bằng phép trừ, nên một máy giữ nhiều người hơn số đếm của nó sẽ sinh phiên bản
  âm, bị hợp đồng từ chối, và **đúng cái cửa cần đẩy lại cả danh sách là cái cửa không bao giờ
  nhận được**. Một lượt đồng bộ lại lấy **N + 1 số mới** — `REPLACE_ALL` cộng N lệnh — ở trên cả số
  máy chủ giữ lẫn số cửa báo, trong một câu lệnh, nên nó chạy được từ mọi trạng thái kể cả khi
  cửa đi trước.
- **Kiosk chỉ lùi phiên bản khi máy chủ bảo nó lùi, và chỉ tiến từng bước một.** Giao ít nhất
  một lần nghĩa là hai lần đẩy có thể tới lệch thứ tự, và một bản tin cũ tới sau vừa ghi đè mặt
  mới vừa kéo số đếm xuống. Luật ở firmware có ba nửa. Bản tin **đếm tăng** — `ASSIGN`,
  `UPSERT`, `DELETE`, `DELETE_EMPLOYEE`, `REVOKE` — chỉ được áp khi mang **đúng số kế tiếp** của
  số đang giữ. Không lớn hơn số đang giữ thì là tin cũ: bỏ hẳn, không ghi số. Lớn hơn số kế tiếp
  thì là **khe hở** — một tin ở giữa đã rơi — và máy dừng áp mọi tin đếm tăng cho tới lượt
  `REPLACE_ALL` sau, vì áp tiếp là nhảy qua đúng tin đã mất rồi báo số khớp. `REPLACE_ALL` thì
  ngược lại, **luôn áp dụng và đặt số đang giữ bằng số nó mang**, kể cả khi số ấy nhỏ hơn.
- **Một cửa, một người gửi.** Máy chủ giữ số kế tiếp và phát tin của một cửa theo đúng thứ tự
  số: lấy số và gửi tin nằm trong cùng một khoá của cửa ấy, và một lượt đồng bộ lại lấy trọn dải
  số của nó trong một câu lệnh. Không thì một lượt gán chen giữa một lượt đồng bộ lại sinh ra
  khe hở ngay trên đường sửa chữa. Mỗi cửa chỉ có một lượt đồng bộ lại chạy một lúc, và hội tụ
  chạy khi số của cửa **khác** số máy chủ giữ, cả khi cửa đi trước — cơ sở dữ liệu vừa khôi phục
  từ bản sao lưu cũ hơn cửa (§9.22) — chứ không chỉ khi cửa tụt lại. Heartbeat tới lúc một lượt
  đang chạy, hay được nhận trước khi lượt trước xong, không mở lượt mới; cửa báo một số nằm giữa
  mốc mở màn của lượt trước và số máy chủ giữ mà vẫn đang tiến thì được để yên một nhịp, còn báo
  cùng số đó hai nhịp liền thì phát lại. Hàng đợi roster trên máy đủ sâu cho một lượt đồng bộ lại
  (§5.3 `q_roster`), và đầy thì bên nhận tin **chờ** chứ không vứt.
- **Vì sao `REPLACE_ALL` được miễn.** Nó không phải một bước đếm mà là một lời tuyên bố lại:
  `resync` phát cả danh sách từ mốc `top − số dòng`, và một cửa sống lâu có số phiên bản lớn
  hơn số người nó giữ rất nhiều — mỗi lượt gán, thu hồi, hay lan mẫu đều đẩy số lên trong khi
  số dòng thì không. **Mốc mở màn gần như luôn thấp hơn số kiosk đang giữ.** Đem cùng phép so
  sánh áp lên `REPLACE_ALL` là vứt bỏ phần đầu của mọi lượt đồng bộ lại, và cái mất không phải
  số dòng mà là **hai thứ đúng ra phải biến mất**. Chạy chính vị từ ấy trên lượt `resync` máy
  chủ phát thật — kiosk đang ở 98 giữ một người đã nghỉ và một mẫu cũ, máy chủ ở 100 với ba
  người: luật miễn `REPLACE_ALL` ra đúng ba dòng, mẫu mới, không còn người đã nghỉ; luật lọc
  tất ra **bốn dòng, mặt người đã nghỉ vẫn mở được cửa, mẫu cũ vẫn nguyên — mà số phiên bản vẫn
  là 100 nên heartbeat báo khớp**. Hỏng im lặng, đúng thứ luật này sinh ra để chặn.
  🔬 Vị từ đo trên máy chủ dựng, chưa đo trên board: hàng đợi, NVS và bảng mặt chưa ai thấy chạy.


---

### 9.24 Nhật ký kiểm toán: một bảng, một câu hỏi, một bộ từ vựng

`AuditLog` sinh ra để trả lời đúng một câu: **ai đã làm gì với thứ này, lúc nào**. Mọi quyết
định dưới đây chỉ là hệ quả của việc giữ câu ấy trả lời được khi bảng có vài triệu dòng.

**Vấn đề đo được trước khi sửa.** Bảng có 7.488 dòng, trong đó **2.774 dòng (37%) là `/auth`** —
gần như toàn bộ là đăng nhập và gia hạn token. Một lượt gia hạn xảy ra mỗi `JWT_ACCESS_TTL` cho
**mỗi thiết bị**, mà §9.23 luật 5 vừa cho một người nhiều thiết bị, nên con số ấy chỉ có một
hướng đi. Ở quy mô §9.9 giả định, riêng gia hạn đã đủ để nhật ký kiểm toán thành **bảng lớn
nhất trong cơ sở dữ liệu**, và lần đổi lương duy nhất trong ngày nằm lẫn giữa hàng vạn dòng
không ai từng đọc.

**Luật 1 — một lượt gia hạn không phải một quyết định.** Ghi cái gì thì hỏi: sau này có ai truy
ngược tới nó không. Đăng nhập thì có; gia hạn token là **cùng phiên ấy đi tiếp**, không ai quyết
định gì. Route nào như vậy thì đánh dấu ngay tại chỗ khai nó bằng `@NotAudited()`, chứ không để
bộ chặn đoán theo đường dẫn — đường dẫn đổi thì phép đoán lệch mà không ai biết.

**Luật 2 — `action` có đúng một bộ từ vựng, khai một chỗ.** Trước đó cột này chứa lẫn lộn động
từ HTTP (`POST`) với tên nghiệp vụ (`compensation.create`), tức hai ngôn ngữ trong một cột và
không truy vấn nào gộp được chúng. Nay mọi tên nằm ở `audit-actions.ts`, **đúng cùng lý do
§4.3 bắt tên khoá cache nằm ở `cache-keys.ts` và tên hàng đợi ở `queues.ts`**: chuỗi gõ rời rạc
là chuỗi sẽ gõ sai, và không ai liệt kê được hệ thống ghi lại những gì.

**Luật 3 — chủ thể là một cặp, không phải một chuỗi.** `target` cũ khi thì là đường dẫn
(`/users/:id`), khi thì là mã nhân viên (`412`), khi thì là **số người bị di chuyển** trong một
lượt tái cơ cấu. Không gì trong dòng cho biết đang là loại nào. Tách thành `subjectType` với
`subjectId` thì câu **"mọi thứ từng xảy ra với nhân viên 412"** mới có chỉ mục để chạy — mà đó
chính là hình dạng của việc truy ngược: người ta tra từ **đối tượng**, không tra từ route.

Hai hệ quả bắt buộc. **Chủ thể là thứ người ta mở trang ra xem**, nên lương, hợp đồng, nghỉ
việc và mỗi lượt đọc dữ liệu sinh trắc đều nằm dưới **chính nhân viên ấy**, còn mã hợp đồng thì
vào `meta` — chia nhỏ chủ thể ra thành `pay`, `contract`, `biometric` là chia đôi câu chuyện của
một con người thành ba bảng con không nối được với nhau. Và **mỗi loại chủ thể chỉ dùng một loại
định danh**: `employee.offboard` từng ghi mã nhân viên trong khi mọi dòng khác ghi id, nên lượt
nghỉ việc vô hình với chính truy vấn dựng ra để tìm nó.

**Luật 4 — thứ đổi được thành tiền hoặc thành quyền thì ghi cả trước lẫn sau.** Biết lương
thành 20 triệu mà không biết nó vốn là bao nhiêu là nửa câu trả lời, và nửa thiếu đúng là nửa
người ta cần khi có tranh chấp. Lương và vai trò vì thế ghi `{ from, to }`. Khoản tiền nhập tay
cho cả một lượt chạy thì ghi số tiền, không chỉ số dòng: lượt nạp thưởng ghi tổng, lượt nạp chốt
cuối ghi tổng của từng loại — trợ cấp và đối trừ tài sản tách riêng, để một khoản đối trừ không
che được một khoản trợ cấp lớn. **Hồ sơ cá nhân thì ngược lại: chỉ ghi tên trường đã đổi, không
ghi giá trị** — nhật ký không được trở thành bản sao thứ hai của dữ liệu cá nhân, vì quyền xoá ở
§9.22.1 sẽ phải đuổi theo cả hai chỗ.

**Luật 5 — bộ chặn toàn cục ở lại, nhưng là lưới đỡ.** Một route mới mà không ai nhớ ghi nhật
ký vẫn để lại dấu, dưới `subjectType` là `route`. Lưới đỡ nói được **ai, lúc nào, đụng vào đâu**;
nó không nói được **đổi thành gì** — nên thấy một hành động quan trọng còn nằm ở `route` thì đó
là việc chưa làm xong, không phải đã phủ.

**Luật 6 — ghi nhật ký hỏng thì không được làm hỏng việc.** `record()` nuốt lỗi và chỉ log:
mất một dòng ghi chú còn hơn huỷ chính thao tác mà nó mô tả. Đổi lại, nó **không nằm trong giao
dịch** của thao tác ấy, và đó là đánh đổi có chủ ý chứ không phải sơ suất.

**Luật 7 — một file xuất là một lần đọc cả bảng, và nó để lại dấu.** Bộ chặn toàn cục bỏ qua mọi
`GET`, nên thiếu luật này thì không ai biết ai đã tải danh bạ kèm số CCCD, tài khoản ngân hàng và
lương, hay file trả ngân hàng của tháng chín — trong khi §9.22.7 bắt nhật ký truy cập dữ liệu nhạy
cảm sống lâu hơn chính dữ liệu ấy. Mỗi file xuất ghi một dòng `export.*` do chính service ghi:
người tải, bộ lọc như đã gửi, và số dòng trong file — không bao giờ ghi nội dung (luật 4). Chủ thể
là thứ file ấy nói về khi nó nói về một thứ: kỳ lương cho file ngân hàng và sổ lương, pháp nhân
cho D02-LT. File xuất một danh sách thì chủ thể là `export` kèm tên danh sách — `employees`,
`payslips`, `requests`, `disputes`, `certificates`, `profile-changes`, `dependents`, `advances`,
`timesheet`, `assets` —, một loại định danh cho một loại chủ thể như luật 3 đòi.

---

## Nguồn tham khảo

**Model**: [YuNet paper](https://link.springer.com/article/10.1007/s11633-023-1423-y) · [libfacedetection.train](https://github.com/ShiqiYu/libfacedetection.train) · [OpenCV Zoo YuNet](https://github.com/opencv/opencv_zoo/tree/main/models/face_detection_yunet) · [Silent-Face-Anti-Spoofing](https://github.com/minivision-ai/Silent-Face-Anti-Spoofing) · [arcface_torch](https://github.com/deepinsight/insightface/tree/master/recognition/arcface_torch) · [MobileFaceNet paper](https://arxiv.org/abs/1804.07573)

**Dữ liệu — nguồn thật đang dùng** (trang chủ của dataset ở §1.2): [WIDER FACE](https://huggingface.co/datasets/wider_face) · [RetinaFace 5-landmark](https://github.com/deepinsight/insightface/tree/master/detection/retinaface) · [CelebA-Spoof](https://huggingface.co/datasets/Ar4ikov/celebA_spoof) · [NUAA](https://huggingface.co/datasets/akahana/anti-spoofing-nuaaaa) · [UniqueData live](https://huggingface.co/datasets/UniqueData/anti-spoofing_Real) · [UniqueData replay](https://huggingface.co/datasets/UniqueData/anti-spoofing_replay) · [AxonData masks](https://huggingface.co/datasets/AxonData/face-anti-spoofing-dataset) · [MS1MV3](https://huggingface.co/datasets/gaunernst/ms1mv3-recordio) · [Glint360K](https://huggingface.co/datasets/gaunernst/glint360k-wds-gz) · [benchmark nhận diện](https://huggingface.co/datasets/gaunernst/face-recognition-eval) · [LCC-FASD](https://www.kaggle.com/datasets/faber24/lcc-fasd) · [SynthASpoof](https://github.com/meilfang/synthaspoof) · [tên người của LFW](https://ndownloader.figshare.com/files/5976006)

**Nền tảng**: [esp-tflite-micro](https://components.espressif.com/components/espressif/esp-tflite-micro) · [ESP-NN](https://github.com/espressif/esp-nn) · [TFLite Micro memory management](https://github.com/tensorflow/tflite-micro/blob/main/tensorflow/lite/micro/docs/memory_management.md) · [esp32-camera](https://github.com/espressif/esp32-camera) · [ESP-IDF partition table](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/partition-tables.html) · [Pinout board GOOUUU ESP32-S3-CAM](https://github.com/profharris/GOOUUU_ESP32-S3-CAM)
