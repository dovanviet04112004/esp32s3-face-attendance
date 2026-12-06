# Nhánh anti-spoof — sổ đo

Mọi số đã đo được của nhánh chống giả mạo, kèm điều kiện đo. Số chưa chạy trên board
đánh dấu 🔬.

---

## 1. Mirror của CelebA-Spoof chia sẵn ba split, và `valid` không đo được gì

Nguồn là `Ar4ikov/celebA_spoof` — bản đóng gói lại thành parquet, **không phải layout gốc**.
`metas/` rỗng nên không có nhãn identity, cũng không có nhãn kiểu tấn công; cột `Class`
chỉ còn `live`/`spoof`.

Đo trên chính ảnh nguồn, 600 ảnh trải đều bốn parquet mỗi split:

| Split | Độ phân giải | Trung vị KB | < 150 KB | > 300 KB | live |
|---|---|---|---|---|---|
| train | 450×600 | 72,2 | **98,0%** | 1,3% | 34,4% |
| valid | 450×600 | 75,9 | **97,2%** | 1,7% | 34,6% |
| **test** | 480×600 | **415,6** | 4,5% | **86,8%** | 27,8% |

`train` và `valid` trùng nhau trên cả ba chiều — cùng độ phân giải, cùng mức nén, cùng tỉ
lệ lớp. Chúng là **một mẻ**. `test` là mẻ khác: cùng số điểm ảnh nhưng nặng gấp 6 lần, tức
nén nhẹ hơn hẳn.

Hệ quả: **`valid` đo độ khớp trong phân bố, không đo khả năng tổng quát hoá.** Một model
tự do đọc vết nén JPEG sẽ đọc vết nén — ảnh chụp lại màn hình rồi nén mạnh có chữ ký rất
riêng, và mọi đòn tấn công trong mẻ train đều mang chữ ký đó.

Điều tra đầy đủ, chạy lại được: [`ml/notebooks/01_celeba_spoof_splits.py`](../../../ml/notebooks/01_celeba_spoof_splits.py).

### Split đang dùng

| | Spec | Shard | Bản ghi |
|---|---|---|---|
| train | `train` | 210 | 419.935 |
| val | `test:0:10` | 10 | 20.000 |
| test | `test:10:` | 20 | 39.191 |

`valid` của mirror **bỏ không dùng**. Cắt theo shard mua được tính lặp lại, **không** mua
được tách biệt danh tính: không có nhãn identity, và thứ tự của mirror đã trộn sẵn hai
lớp, nên một người vẫn có thể nằm cả hai bên.

---

## 2. Teacher CDCN++ — run đầu đã bỏ

Run `20260831-1844`, 30 epoch, EER 0,0134 trên `valid` cũ. **Con số đó không dùng được**,
và bản thân checkpoint cũng không:

- `best.pth` chọn ở epoch 25 theo EER trên mẻ `valid` — tiêu chí chọn mù với tổng quát hoá.
- Train **không có augment nén**, nên nó vẫn học vết nén làm dấu hiệu.

Chấm lại chính checkpoint đó trên mẻ test (giao thức: ngưỡng chốt trên val, áp nguyên sang
test):

| | AUC | EER | APCER | BPCER | ACER |
|---|---|---|---|---|---|
| `valid` cũ | 0,9984 | 0,0134 | — | — | — |
| **test** | **0,9384** | **0,1365** | **0,4028** | 0,0147 | **0,2087** |

Hình dạng lỗi là chẩn đoán: **BPCER 1,5% mà APCER 40%** — mặt thật vẫn nhận tốt, còn 40%
đòn tấn công lọt. Đó là chữ ký của một dấu hiệu bề mặt không chuyển miền được, không phải
của một model kém toàn diện.

Teacher phải chạy lại. Bản chạy lại tự thừa hưởng split mới, augment nén, EMA fused và
`compile`.

---

## 3. Augment nén — cách chữa

Mỗi crop được mã hoá lại JPEG ở chất lượng bốc ngẫu nhiên trong `[30, 95]`, xác suất 0,5,
**chỉ khi train**. Hai view cùng một chất lượng vì chúng là một cảnh. Augment vào split
dùng để chọn checkpoint sẽ làm dịch chuyển chính cái đích, nên val/test không bao giờ bị.

Giá phải trả, đo trên reader: **4.211 → 3.951 ảnh/s** (−6%), trong khi bước train chỉ tiêu
thụ ~1.735, nên nó không thành nút thắt.

---

## 4. Chi phí một bước, và ba lần sửa

Đo ở batch 96, 120 bước sau 30 bước làm nóng:

| Cấu hình | ảnh/s |
|---|---|
| loader riêng | 4.181 |
| step thuần | 1.659 |
| step + clip + EMA (gốc) | **1.299** |
| … EMA fused | 1.545 |
| … + `compile` | **1.873** |
| … + `reduce-overhead` | 2.145 |

Ba thứ tìm ra khi soi vì sao main process ghim 105% CPU còn GPU chỉ 57%:

1. **`ModelEma.update`** dựng lại cả hai `state_dict` mỗi bước rồi lặp Python từng tensor
   với `mul_` + `add_` — hàng trăm kernel tí hon mỗi bước. Ăn **22%** của bước; sau khi gộp
   bằng `_foreach_*` còn **5%**. Phép toán không đổi: test so bằng `torch.equal`.
2. **`compile` chưa từng được bật cho nhánh này** — nó nằm ở config recognition. Trớ trêu
   là nhánh model nhỏ nhất, nơi overhead Python nặng nhất, lại là nhánh thiếu nó.
3. **`reduce-overhead` (CUDA graphs)** hơn thêm 15% trên benchmark, **không bật**: tỉ lệ
   benchmark→thực tế đo được là 63%, nên thực tế chỉ còn ~9%, mà §3.7 cũ buộc bật cho cả arm
   A3 dài ~13 giờ và graph capture đòi shape tĩnh.

Epoch thật: **7 phút 19 → 4 phút 35** (−37%).

> Con số "4 phút/epoch" trong config trước đây lấy từ micro-benchmark trên dữ liệu tổng
> hợp, chưa từng có epoch nào chạy như thế. Mọi số ở mục này ghi rõ là benchmark hay là
> epoch thật.

---

## 5. Bảng đối chứng A — có teacher hay không (§3.7 cũ)

> **Đo ở crop 80×80, hai backbone.** Bản đang deploy là một backbone ở **81×81**; số của nó
> ở §31 và §33. Hai bộ số không so thẳng với nhau được.

| Arm | Cách train | AUC val | EER val | **ACER trên `test:10:`** |
|---|---|---|---|---|
| **A0** | task loss, không teacher | 0,9605 | 0,1064 | **0,0973** |
| **A3** | A0 + logit + depth map + contrastive depth | chưa chạy | chưa chạy | chưa |

Cổng nhánh: **ACER < 5%** sau INT8. A0 trượt khoảng hai lần.

**Con số 5% chưa có căn cứ đo đạc.** Nó nằm ở `TASKS.md` E6-T6, và tìm khắp KẾ HOẠCH không
thấy chỗ nào dẫn nó ra từ một phép đo. Tham chiếu anti-spoof duy nhất là §1.1: CDCN++ ACER
0,2% trên **OULU-NPU P1** — mà chính §1.2 đã ghi rằng dự án này *"không thay được khả năng
so số trực tiếp với bảng trong bài báo CDCN++"* và không có giao thức OULU. OULU là phòng
lab; CelebA-Spoof là ngoài đời.

Số đo khớp với chẩn đoán đó: model qua cổng thoải mái trên bộ kiểm soát (NUAA EER 1,14%,
Axon đòn phẳng 0–8,75%) và trượt trên CelebA-Spoof (9,73%). Nhánh detect đã gặp đúng lỗi
này — ba số WIDER đo ở độ phân giải gốc đem làm cổng cho model 160×120 — và KẾ HOẠCH §3 xử
bằng cách định nghĩa miền phục vụ rồi đặt cổng trên đó, vẫn báo cáo đủ số gốc bên cạnh.

Anti-spoof cần đúng cách làm ấy, nhưng **phải định nghĩa miền trước khi nhìn số nó sinh
ra**, nếu không thì là chọn cho vừa. Việc đó cần tập tự thu (§10) và phải qua §1.2.

### A0 — `20260901-0717_b326cd5_6706a4`, 60 epoch, best ở epoch 47

> **Đo ở crop 80×80, hai backbone.** Bản đang deploy là một backbone ở **81×81**; số của nó
> ở §31 và §33. Hai bộ số không so thẳng với nhau được.

Chấm bằng `eval.py`, ngưỡng chốt trên `test:0:10` rồi áp nguyên sang `test:10:`:

| | n | AUC | APCER | BPCER | ACER |
|---|---|---|---|---|---|
| val `test:0:10` | 20.000 | 0,9605 | — | — | EER 0,1064 |
| **test `test:10:`** | 39.191 | **0,9698** | **0,0863** | **0,1082** | **0,0973** |

Hai lớp lỗi giờ **cân nhau** (0,086 so với 0,108), khác hẳn teacher cũ (0,403 so với 0,015). Đường
tắt vết nén đã bị chặn.

**BPCER 0,1082 đáng lo ngang APCER**: cứ 9 lần chấm công thật thì 1 lần bị từ chối. Với
kiosk, phiền hơn việc lọt vài đòn tấn công.

Đường cong val (EER, val mỗi 2 epoch): 0,1554 → 0,1352 → 0,1297 → 0,1290 → 0,1307 →
0,1173 → 0,1261 → 0,1122 → … → **0,1064 (epoch 47)** → 0,1279 (epoch 59). Đáy ở epoch 47,
đúng đoạn cosine kéo LR xuống mạnh; 12 epoch cuối đi ngược. Val loss leo đều 0,52 → 1,83
trong khi train loss rơi 0,042 → 0,0023 — nhớ tập train, nhưng `best.pth` giữ đúng đáy.

---

## 6. Chẩn đoán khác miền — model thua kiểu tấn công nào

Chấm A0 trên hai bộ ngoài, **ở ngưỡng mà tập nhà đã chọn** (0,997355). Fit lại ngưỡng trên
bộ ngoài sẽ đo "bộ đó dễ hay khó" thay vì đo khả năng chuyển miền.

Mặt do chính nhánh detect tìm (`xdomain_crop.py`), không lấy box ground-truth: crop mà
kiosk không tự tạo ra được thì không phải phép thử công bằng. **100% ảnh dò được mặt** ở
cả hai bộ, kể cả trên mặt nạ silicone và ảnh phát lại.

### NUAA — ảnh in, miền hoàn toàn khác

| n | AUC | EER | APCER | BPCER | HTER |
|---|---|---|---|---|---|
| 5.110 | **0,9992** | **0,0114** | **0,0006** | 0,1987 | 0,0996 |

Chuyển miền **rất tốt**: webcam 2010, camera khác, nén khác, mà EER tốt hơn trên chính
CelebA-Spoof **8 lần** và chặn 99,94% đòn tấn công. HTER 0,0996 gần như toàn bộ đến từ
BPCER — ngưỡng nhà (0,9974, rất chặt) không mang sang được phân bố ảnh live của NUAA.

**Đây là bằng chứng bác bỏ giả thuyết "9,7% là do lệch miền dữ liệu".**

### AxonData — APCER theo từng kiểu tấn công

| Kiểu | n | APCER |
|---|---|---|
| cut-out | 120 | **0,0000** |
| replay mobile | 80 | 0,0125 |
| 3D paper mask | 288 | 0,0312 |
| replay display | 45 | 0,0667 |
| wrapped 3D paper | 80 | 0,0875 |
| **textile 3D mask** | 184 | **0,2500** |
| **silicone mask** | 88 | **0,3523** |
| **latex mask** | 80 | **0,5875** |

Ranh giới sạch: **mọi tấn công phẳng đều bị chặn** (0–8,75%), **mặt nạ vật liệu 3D lọt ồ ạt**
(25–59%).

Nguyên nhân là **lỗ hổng phủ, không phải lỗi học**: CelebA-Spoof không chứa một mặt nạ 3D
nào. Và depth map **không cứu được** loại này — mặt nạ latex đeo trên mặt có gò nổi thật,
đúng đặc trưng mà teacher CDCN++ học, nên teacher cũng bị lừa. Depth map là thuốc cho tấn
công **phẳng**, mà tấn công phẳng thì A0 đã giải xong.

Không train được trên Axon: **đa dạng bằng 2** — latex có đúng 2 chiếc mặt nạ (Mask_6,
Mask_8), silicone 2, textile 2 người; phía live chỉ 24 ảnh selfie. Các bộ khác trên
HuggingFace (`silicone-mask-dataset` 58 video, `mask-face-anti-spoofing-dataset` 53 mẫu)
đều là mẫu quảng cáo, bản đầy đủ bán thương mại, và **cùng một nhà cung cấp AxonData** nên
train chéo giữa chúng vẫn quẩn trong một miền.

BPCER 0,4167 trên selfies tính trên **24 ảnh** (mỗi ảnh 4,2%) — nhiễu cộng lệch ngưỡng,
không kết luận được gì.

**Kết luận phạm vi**: mặt nạ 3D nằm ngoài mô hình mối đe doạ của kiosk điểm danh, được ghi
nhận thành giới hạn đã định lượng. Hướng khắc phục nếu cần sau này: NIR (da và latex phản
xạ hồng ngoại khác nhau) hoặc rPPG (latex không có mạch đập) — cả hai đều đụng §2, §5, §6
nên phải qua §1.2.

---

## 7. Đích depth phủ 71,2% lên hậu cảnh

Teacher đọc crop **wide**, nơi `scaled_box` để hộp mặt chiếm **14,1% diện tích**. Gò Gauss
`sigma=0.28` vẽ cho crop tight, và `l1_loss` tính trên toàn bản đồ không mask:

| `sigma` | Khối lượng đích trên mặt | Trên nền |
|---|---|---|
| 0,28 — gò phủ cả khung | 28,8% | **71,2%** |
| 0,104 — thu theo cạnh hộp | 86,4% | 13,6% |
| **mask hộp + gò** (đã chốt) | **100%** | 0% |

Mẫu live bắt bức tường phía sau nhận giá trị "bề mặt sống", mẫu spoof bắt chính bức tường
đó bằng 0 — mà CelebA-Spoof quay hai lớp trong cùng những căn phòng. **71,2% loss dạy phần
nền mang nhãn lớp**, đúng đường tắt mà giám sát depth sinh ra để chặn.

Che mặt nạ không thôi thì hỏng chiều ngược lại: ngoài hộp hai lớp cùng đích 0, nên bản đồ
phẳng — đáp án suy biến — chỉ còn tốn 0,0585 thay vì 0,4160. **L1 lấy trung bình riêng
trong và ngoài hộp rồi cộng**, đưa giá về đúng 0,4160 nhưng lần này toàn bộ từ vùng mặt.

Run teacher `20260901-1239` chạy trên công thức hỏng, dừng ở epoch 11. Đường cong của nó
giữ lại làm hàng đối chứng "trước khi sửa":

| epoch | 1 | 3 | 5 | 7 | 9 | 11 |
|---|---|---|---|---|---|---|
| EER | 0,4995 | 0,2203 | 0,1919 | 0,1762 | 0,1673 | 0,1607 |

Chia LR ở epoch 10 không đổi gì (mốc null đặt trước: 0,162; thực tế 0,1607), tức nó bão hoà
quanh 0,16 — trên cả 0,1365 của bản teacher cũ và 0,1064 của student.

---

## 8. Năm phép augment còn thiếu — chưa kết luận được

KẾ HOẠCH §3 lớp 2 khai sáu phép; code chỉ có lật ngang và nén JPEG. Bổ sung nhiễu
Poisson-Gaussian, lệch cân bằng trắng, vignette, motion blur, ngược sáng — mỗi mẫu rút tham
số một lần rồi áp cho **cả hai view**, gồm chung một luồng nhiễu vì crop tight nằm giữa crop
wide nên cùng điểm ảnh cảm biến xuất hiện hai lần.

Giá phải trả, đo trên reader: **1.534 img/s** khi dùng Poisson thật → **2.876 img/s** sau khi
thay bằng Gauss cùng phương sai, cache lưới toạ độ và bỏ `sqrt` thừa ở vignette. Bước train
tiêu thụ ~1.735 nên reader hết là nút thắt.

A0 bản augment (`20260901-1508`), so với A0 cũ ở **cùng epoch**:

| epoch | 1 | 3 | 5 | 7 | 9 | 11 | 13 | 15 | 17 | 19 |
|---|---|---|---|---|---|---|---|---|---|---|
| augment | 0,2058 | 0,1772 | 0,1629 | 0,1592 | 0,1631 | 0,1532 | 0,1624 | 0,1485 | 0,1598 | 0,1639 |
| cũ | 0,1554 | 0,1352 | 0,1297 | 0,1290 | 0,1307 | 0,1173 | 0,1261 | 0,1122 | — | — |

Khoảng cách co tới epoch 7 (0,0504 → 0,0302) rồi ngừng, sau đó dao động 0,148–0,164 không
có hướng. Mốc đặt trước ở epoch 5 là **≥ 0,145 tại epoch 15 nghĩa là không trả công**; kết
quả 0,1485, trượt.

**Nhưng phép đo này chỉ kết luận được cho CelebA-Spoof val, không cho thiết bị.** Tập val là
ảnh sạch, còn năm phép augment mô phỏng đúng đường OV5640 — chấm chúng bằng ảnh sạch là đo
trên miền chúng không nhắm tới. Câu "augment có lợi hay hại" **chỉ trả lời được khi có tập
tự thu**, và khi đó phải chấm cả hai checkpoint.

---

## 9. OV5640 thật — ba số đầu tiên trên miền thiết bị

Board ESP32-S3 + OV5640 (PID `0x5640`) phát MJPEG, host chạy detect → anti-spoof qua
`ml/bench/live_demo.py`. Crop cắt đúng đường của shard train (hộp vuông hoá, JPEG q95 ở
128 px, resize 80).

| | Số đo |
|---|---|
| Detect trên một khung 640×480 | 1 mặt, điểm 0,708, hộp **128×138 px**, 50 ms |
| Anti-spoof cùng khung | liveness **0,993633** so với ngưỡng 0,997355 → **SPOOF** |
| Một phiên 66 khung | live 21,2% · spoof 42,4% · không thấy mặt 36,4% |

**Mặt thật bị gọi SPOOF, thiếu đúng 0,0037.** Ngưỡng nằm sát 1 tới mức đó vì phân bố
CelebA-Spoof bão hoà; sang cảm biến khác thì biên đó không còn nghĩa.

Quan sát khi xem trực tiếp trên board: **mặt chính diện ra LIVE, mặt quay nghiêng ra SPOOF.**
Giả thuyết lúc đó là model học tương quan **tư thế** thay vì học độ nổi.

**Giả thuyết này đã bị bác, hai lần.** Đo phân bố tư thế của 250 crop mỗi lớp trong tập
train bằng landmark của detector: yaw trung bình **live 0,1381 · spoof 0,1273** — hai lớp
gần như y hệt, spoof còn chính diện hơn một chút. Không có tương quan nào để mà học. Rồi
chấm trực tiếp trên ảnh camera: khung yaw cao nhất (0,3177) lại cho liveness cao nhất
(0,999746), còn khung bị gọi SPOOF có yaw 0,0849, gần như chính diện.

Nguyên nhân thật của quan sát trên board là **phơi sáng** — xem mục dưới — và ở phần đo trên
điện thoại là **ảnh nằm ngang 90°** do virtual camera của Windows. Cả hai đều là hỏng ở khâu
lấy ảnh, không phải ở model. §10 đo lại trên ảnh dựng đứng và đủ sáng: nghiêng đầu, ngẩng
cúi, ngược sáng đều đạt 0,9999.

**Đã kiểm chứng sơ bộ trên chính board.** Ngưỡng 0,997355:

| Tư thế | n | liveness | Gọi LIVE |
|---|---|---|---|
| chính diện, loạt liên tiếp | 11 | tb 0,997958 · max 0,999994 | **90,9%** |
| chính diện, quality 10 | 2 | 0,999974 | 100% |
| chính diện, quality 4 | 1 | 0,999854 | 100% |
| **nghiêng, hơi cúi** | 1 | **0,993633** | **0%** |

Chính diện đọc ~0,9999, nghiêng đọc 0,9936 — chênh ~0,006 và **ngưỡng nằm đúng giữa**.
Người dùng quan sát trực tiếp trên luồng video: đổi góc mặt là chuyển sang SPOOF ngay, lặp
lại nhất quán.

Phép so có kiểm soát **loại được chất lượng ảnh** khỏi danh sách nghi phạm: cùng người cùng
vị trí, quality 10 và quality 4 đều cho 0,9999 và 100% LIVE. Cơ chế nén hai lần có thật
nhưng ở dải này không phải yếu tố quyết định.

🔬 **n=1 cho nhóm nghiêng, và nhóm đó về sau hoá ra là ca ngược sáng chứ không phải ca tư
thế.** Bảng này giữ lại làm ghi chép, kết luận đúng nằm ở §10.

### Phơi sáng lay điểm số mạnh hơn biên của ngưỡng 50 lần

Cùng người, cùng model, chỉ khác ánh sáng:

| Điều kiện | liveness |
|---|---|
| đủ sáng, chính diện | 0,9999 |
| ngược sáng, mặt nằm trong bóng | **0,683** |

Biên độ do ánh sáng: **0,32**. Khoảng cách từ mặt thật tới ngưỡng: **0,006**.

Nguyên nhân đo được: AE của OV5640 đo sáng **cả cảnh**. Camera chĩa lên trần sáng nên nó
hạ phơi sáng để cứu trần, dìm mặt vào bóng; mặt tối thì mất kết cấu da, mà kết cấu da là
thứ model dùng để tách da thật khỏi mặt phẳng in. Cùng cơ chế ấy làm màn hình điện thoại
cháy trắng và loé khi đưa vào khung.

**Hệ quả kiến trúc**: nếu phơi sáng trôi tự do thì không có ngưỡng cố định nào bền — hiệu
chỉnh hôm nay, đổi giờ trong ngày là sai. Chính sách phơi sáng của `drv_camera` nằm ở
**thượng nguồn** của ngưỡng anti-spoof. KẾ HOẠCH hiện **không quy định** chính sách này.

Ba hướng, chưa chốt, phải qua §1.2: AE đo cả cảnh (đã đo là hỏng cả hai chiều) · AE đo theo
hộp mặt do detector trả về · phơi sáng cố định (lặp lại được nên ngưỡng bền, hỏng khi ánh
sáng phòng đổi nhiều).

**Một cái bẫy khi nghiệm thu**: nếu màn hình cháy tới mức detector không tìm ra mặt, đòn
tấn công thất bại **vì detect không bắt được, không phải vì anti-spoof chặn được**. Ghi
nhận đó là "chặn được" là tự lừa mình; kẻ tấn công chỉ cần hạ độ sáng màn hình. Mọi phép đo
APCER phải tách riêng "bắt được mặt rồi từ chối" khỏi "không bắt được mặt".

### Chất lượng ảnh camera — cơ chế nén hai lần

Crop train sinh từ ảnh gốc rồi nén JPEG q95. Ảnh OV5640 thì **đã nén sẵn trên board** mới
bị crop và nén lại q95 — một lịch sử nén tập train chưa từng có, trên đúng nhánh mà §3 đã
chứng minh là bám vào vết nén.

Quét `jpeg_quality` của driver (số nhỏ là chất lượng cao):

| quality | KB mỗi khung VGA | blockiness |
|---|---|---|
| 4 | 32,9 – 39,5 | **1,67** |
| 8 | 18,3 | 2,23 |
| 10 (mặc định cũ) | 15,6 | — |

Chốt **quality 4 khi thu dữ liệu** (gấp 2,5 lần dữ liệu, ít vết block hơn) và giữ 10 khi
xem trực tiếp, vì 39,5 KB/khung trên 119 KB/s chỉ còn ~3 fps.

So sánh khác giữa ảnh OV5640 và crop CelebA-Spoof **chưa kết luận được**: phép đo lấy bức
tường phẳng so với ảnh mặt, nên `sharp` và `std` thấp là do nội dung. Chỉ số ít bị nhiễu
duy nhất là độ sáng — OV5640 đọc 142,2, nằm trong dải p10–p90 của tập train (73,9–151,5).

🔬 Mức ảnh hưởng lên chính điểm liveness **chưa đo**, vì cần khuôn mặt trong khung.

Chi phí host, đo trên CPU: detect 50 ms + anti-spoof 62 ms = **112 ms, ~9 fps**. Đường
truyền mới là nút thắt: camera tự chụp được **10,9 fps** (16,2 KB/khung) nhưng qua WiFi chỉ
về **1,3 fps**. Nguyên nhân là cửa sổ TCP và buffer gửi LWIP mặc định 5.760 byte; nâng lên
65.534 và bật AMPDU cho **6,95 fps, 119 KB/s** — gấp hơn 5 lần. Con số này đáng nhớ khi viết
`drv_camera` thật.

---

## 10. Bộ thước 48 khung trên camera thật — và ba kết luận bị bác

Điện thoại qua virtual camera của Windows, 1280×720, ảnh **dựng đứng và đủ sáng** — hai điều
kiện mà mọi phép đo trước đó của nhánh này đều thiếu. Bốn nhóm, 12 khung mỗi nhóm, chấm bằng
A0 `20260901-0717` ở ngưỡng 0,997355:

| Nhóm | n | cỡ mặt | liveness tb | dải | Đúng |
|---|---|---|---|---|---|
| `live_vua` — cách một cánh tay | 12 | 349 px | 1,0000 | 1,0000 | **100%** |
| `live_kho` — nghiêng, ngẩng cúi, ngược sáng | 12 | 319 px | 0,9999 | 0,9995–1,0000 | **100%** |
| `live_gan` — sát camera | 12 | 696 px | 0,2538 | 0,166–0,413 | **0%** |
| `attack_anh` — ảnh thẻ in | 12 | 235 px | 0,0035 | 0,0003–0,0106 | **100%** |

**Tư thế và ngược sáng không phải vấn đề.** Nhóm `live_kho` gộp cả hai và đạt 0,9999. Ba kết
luận trước của nhánh — model bám tư thế (§9), phơi sáng lay điểm mạnh hơn biên ngưỡng 50 lần
(§9), nén hai lần là thủ phạm (§9) — đều rút ra từ **ảnh hỏng ở khâu thu**: OV5640 cháy sáng
vì AE đo cả trần nhà, rồi ảnh điện thoại nằm ngang 90°. Đo trên ảnh đúng thì cả ba biến mất.

**Chỉ còn một lỗi thật: đứng gần.** Mặt 696 px cho 0,166–0,413, trượt sạch. Ba cách cắt crop
đã thử ở khoảng cách đó (cắt cụt · đệm viền · vuông lọt khung) đều bị gọi tấn công, nên
nguyên nhân là phân bố train chứ không phải phép cắt: đứng gần thì quanh mặt **không còn
phòng** cho view wide, và không phép cắt nào lấy lại được thứ camera chưa chụp.

### Ngưỡng đang đặt sai chỗ, và sửa được ngay

| | Mặt thật | Tấn công |
|---|---|---|
| Thấp nhất / cao nhất | **0,1661** | **0,0106** |

Hai lớp cách nhau **15 lần**. Model phân biệt tốt; cái vạch mới là chỗ sai:

| Ngưỡng | Nhận đúng mặt thật | Chặn tấn công |
|---|---|---|
| 0,997355 — vay từ CelebA-Spoof | **67%** | 100% |
| ~0,17 — đo trên chính thiết bị | **100%** | **100%** |

Đổi mỗi hằng số ngưỡng là từ 67% lên 100%, **không train lại gì**. Đây là bằng chứng đo được
cho luận điểm ở §5: cổng và ngưỡng vay từ miền khác thì không có nghĩa.

🔬 **n=48, một người, một phòng, một buổi.** Đủ để kết luận 0,997355 sai, **chưa đủ** để chốt
con số thay thế cho sản phẩm.

---

## 11. Ảnh wide dựng sai — nguyên nhân gốc của mọi số ở §9 và §10

### 11.1 Cái hỏng

`scaled_box` phóng hộp mặt quanh tâm, vuông hoá, rồi **clamp về trong khung**. Clamp một
hình vuông vào khung trả ra hình **chữ nhật**; `resize` về vuông sau đó là kéo méo mặt.

Đo trên 48 khung camera thật, hộp wide 2,7×:

| Nhóm | Mất hộp wide | Tỉ lệ cạnh | Mặt chiếm crop |
|---|---|---|---|
| live_gan (ngồi sát) | **74%** | **1,78** | **0,97** |
| live_vua (một cánh tay) | 24% | 1,31 | 0,48 |
| live_kho (nghiêng, ngược sáng) | 16% | 1,20 | 0,44 |
| attack_anh (ảnh thẻ) | 11% | 1,13 | 0,42 |
| *train kỳ vọng* | *0%* | *1,00* | *0,37* |

Không phải lỗi biên hiếm: ở khoảng cách dùng bình thường đã mất 24%. Và **thứ tự méo trùng
thứ tự nhãn** — tấn công méo ít nhất vì ảnh thẻ bị giơ xa hơn mặt người.

### 11.2 Clamp không phải chỗ hỏng, méo tỉ lệ mới là

Đo trên 3 shard train (n=13.548): clamp có đầy trong train, model quen rồi.

| | Mất hộp trung bình | Mất > 50% | Lệch cạnh > 1,5 | Mặt chiếm crop |
|---|---|---|---|---|
| live (n=4.596) | 34,7% | 26,7% | **4,6%** | 0,53 |
| spoof (n=8.952) | 40,7% | 39,8% | **0,4%** | 0,58 |

Lệch cạnh 1,78 của mặt gần nằm trong đuôi dưới 5% mà train từng thấy. Mặt chiếm 0,97 thì
nằm ngoài hẳn.

### 11.3 Bốn cách dựng, cùng một bộ trọng số

Chỉ đổi ảnh wide, không train lại, không đổi ảnh tight:

| Cách dựng | live_gan | live_vua | attack_anh | Cách biệt |
|---|---|---|---|---|
| Clamp rồi kéo về vuông | 0,2538 | 1,0000 | 0,0035 | 15,6× |
| Đệm phản chiếu cho đủ 2,7× | 0,0823 | 0,9999 | 0,0160 | — |
| Lấy tight làm wide | 0,9953 | **0,0002** | 0,3195 | — |
| **Ô vuông lớn nhất lọt khung** | **0,9957** | **0,9999** | **0,0027** | **108×** |

Đệm cho vuông làm **tệ hơn** clamp. Nên thủ phạm không phải méo tỉ lệ đơn thuần — ngữ cảnh
**bịa ra**, dù bằng kéo giãn hay phản chiếu, bị model đọc là dấu hiệu tấn công. Ở mặt gần
trong khung hình **không tồn tại** ngữ cảnh 2,7×; cách duy nhất đúng là thu tỉ lệ lại.

Qua đường code thật sau khi sửa, cả tight lẫn wide đều dựng bằng `fitted_box`: thật thấp
nhất **0,9927**, tấn công cao nhất **0,0073**, cách biệt **136×**.

### 11.4 Nhánh wide gánh bao nhiêu

Thay wide bằng tight rồi đo lệch điểm:

| Nhóm | Có wide | Mù wide | Lệch |
|---|---|---|---|
| attack_anh | 0,0035 | 0,3195 | 0,3160 |
| live_vua | 1,0000 | 0,0002 | 0,9998 |

Phần lớn khả năng bắt tấn công đi qua ngữ cảnh. Đây là lý do zoom toàn cục ở §8 phá biên:
nó bóc ngữ cảnh wide trên **mọi** mẫu.

### 11.5 Tấn công ở cự ly gần — lỗ hổng dự đoán, không có thật

Lo ngại: ô vuông lọt khung thu về ~1,0× ở mặt gần, hết viền để bắt. Đo trên nhóm mới
`attack_gan` (giơ ảnh thẻ / màn hình sát camera):

| Nhóm | n | Trung bình | Dải | Chặn |
|---|---|---|---|---|
| attack_gan | 3 | **0,0006** | 0,0000–0,0019 | 100% |
| attack_anh | 12 | 0,0027 | 0,0004–0,0073 | 100% |

Tấn công gần chấm **thấp hơn** tấn công xa. Dí sát màn hình thì lưới điểm ảnh và moiré rõ
hơn, mà đó là dấu hiệu **trong** khuôn mặt — nhánh tight đọc được. Mất ngữ cảnh ở cự ly gần
rơi đúng lúc dấu hiệu trong mặt mạnh nhất.

🔬 **n=3, và là ảnh chụp bằng điện thoại chứ không phải khung từ camera kiosk.** Đủ để nói
lỗ hổng không tồn tại như đã lo, **chưa đủ** làm số nghiệm thu.

### 11.6 Kéo theo: đích depth

`FACE_FRACTION = 1 / 2,7` là hằng số, nhưng mặt chiếm trung bình 0,53 (live) và 0,58
(spoof) cạnh khung. Gò Gauss bị đặt lệch trên phần lớn dữ liệu, và phần lệch rơi đúng vào
vùng mặt — chỗ duy nhất phân biệt hai lớp. Teacher chưa train lại lần nào từ khi sửa đích
ở §7, nên bắt được trước khi tốn giờ GPU.

---

## 12. A0 trên crop đã sửa + augment phơi sáng

Run `20260902-0140_0212c98_6706a4`, 60 epoch, seed 42, EER tốt nhất **0,1371** ở epoch 57.
Không đặt cạnh EER của các run trước được: val split sinh lại trên crop mới, hai bên chấm
trên hai bộ ảnh khác nhau.

```
ep 1  0,2409    ep 21  0,1719    ep 39  0,1559    ep 55  0,1420
ep 11 0,1765    ep 29  0,1759    ep 45  0,1509    ep 57  0,1371
```

Phẳng suốt epoch 11–30 rồi đuôi cosine kéo xuống: 20 epoch cuối đóng góp gần một phần tư
tổng mức giảm. Cắt ngắn lịch là vứt đúng phần đó.

### 12.1 Bất biến phơi sáng — đã đạt

Ép tối và bẹt tương phản trên chính khung mà mỗi model đang chấm đúng:

| `live_vua` | Model cũ | A0 mới |
|---|---|---|
| Nguyên bản | 0,9999 | 0,9969 |
| Tối 15%, tương phản 80% | **0,0262** | **0,9920** |
| Tối 30%, tương phản 65% | 0,0066 | 0,9872 |
| Tối 45%, tương phản 50% | — | 0,9451 |

Mất 94% điểm xuống còn mất 0,5%. Đây là phép đo thẳng vào cơ chế ở §11.6 và nó đóng lại.

### 12.2 Cú đảo ở khoảng cách xa — đã hết

| Nhóm camera thật | Model cũ | A0 mới | |
|---|---|---|---|
| Mặt rất xa (163 px) | 0,1403 | **0,9979** | từ chối nhầm → nhận đúng |
| Màn hình laptop ở xa (121 px) | 0,9295 | **0,0222** | lọt → chặn 100% |
| Mặt sát camera | 0,9963 | 0,9999 | giữ |
| Mặt một cánh tay | 0,9999 | 0,9969 | giữ |
| Quay đầu, nghiêng, ngược sáng | 0,9999 | 0,9992 | giữ |
| Ảnh thẻ ở cự ly vừa | 0,0027 | 0,0022 | giữ |

Ở model cũ, xa thì mặt thật bị gọi là giả còn màn hình được gọi là thật. Cả hai chiều đều
đảo lại đúng.

### 12.3 Hai lỗ còn lại

**Đòn màn hình ở cỡ mặt trung bình lọt.** Nhóm `attack_gan` chỉ có 3 khung và chúng không
đồng ý với nhau:

| Khung | Cạnh mặt / cạnh ngắn khung | Điểm |
|---|---|---|
| 000 | 0,36 | **0,9969** lọt |
| 001 | 0,77 | 0,0006 |
| 002 | 0,79 | 0,0045 |

Dí thật sát thì bắt được, cỡ trung thì lọt. 🔬 **n=3, một khung sai — chưa đủ nói đây là
quy luật hay ngoại lệ**, và cũng chưa đủ để bỏ qua: màn hình lọt ở 0,997 là lỗi mở cửa.

**`live_xa` bất định**: trung bình 0,7349, dải 0,1994–0,9929. Khung thấp nhất cũng là khung
nhoè nhất, nhưng tương quan giữa điểm và độ nét chỉ **+0,378** trên 20 khung, và hai khung
cùng độ nét 34 chấm 0,27 với 0,99. Nhoè chỉ giải thích một phần.

Hai lỗ này là lý do **chưa chạy teacher và A3**: bảng đối chứng A chỉ có nghĩa khi arm nền
đã dùng được, mà một đòn tấn công lọt ở 0,997 thì chưa.

### 12.4 Ngưỡng 0,997355 một mình từ chối 12–18% mặt thật

Chấm 6.000 bản ghi `test:10:13` bằng cả hai bộ trọng số, cùng crop, cùng đường code:

| | live p5 | live p25 | attack med | EER | thr tại EER |
|---|---|---|---|---|---|
| `20260901-0717` (crop hỏng) | 0,8513 | 0,9991 | 0,0007 | 0,1043 | 0,9811 |
| `20260902-0140` (crop đã sửa) | **0,9739** | **0,9996** | 0,0008 | 0,1072 | 0,9953 |

Quét ngưỡng, BPCER là tỉ lệ **mặt thật bị gọi là giả**:

| Ngưỡng | `0717` BPCER / APCER | `0140` BPCER / APCER |
|---|---|---|
| **0,997355** (đang dùng) | **0,1837** / 0,0602 | **0,1264** / 0,0980 |
| 0,99 | 0,1298 / 0,0871 | 0,0782 / 0,1195 |
| 0,90 | 0,0624 / 0,1454 | **0,0266** / 0,1690 |
| 0,50 | 0,0227 / 0,2226 | 0,0102 / 0,2167 |

Cứ sáu khuôn mặt thật thì một bị từ chối, **trước khi** tính tới tư thế hay ánh sáng. Đây
là cùng một kết luận §10 rút ra trên 48 khung camera, giờ đo lại trên 6.000 bản ghi.

Hạ về 0,90 cắt tỉ lệ từ chối nhầm đi 4,8 lần trên `0140`, đổi lấy APCER tăng từ 0,098 lên
0,169 **trên CelebA-Spoof**. Con số APCER đó không mang sang thiết bị được: §11.3 và §12.2
đo trên khung camera thật cho cách biệt 108–136 lần, tức trên miền thiết bị hai lớp nằm xa
nhau hơn hẳn so với trên bộ mirror này. Ngưỡng phải đo trên miền thiết bị (§19).

`0140` tốt hơn ở **đuôi dưới của lớp thật** — p5 từ 0,8513 lên 0,9739 — mà đuôi dưới chính
là chỗ ngưỡng cắt. Ở đỉnh thì hai bên như nhau (cả hai trung vị 1,0000).

Quét rộng hơn cho `0140`, 20.000 bản ghi `test:10:20` (5.743 thật / 14.257 tấn công):

| Ngưỡng | Mặt thật bị từ chối | Tấn công lọt |
|---|---|---|
| 0,50 | 0,91% | 31,6% |
| 0,80 | 1,83% | 27,8% |
| **0,90** | **2,61%** | 25,2% |
| 0,99 | 7,30% | 17,7% |
| 0,997355 | 12,33% | 12,6% |

**Cột phải không mang sang thiết bị được.** Trên khung camera thật (§11.3, §12.2) tấn công
nằm ở 0,0022–0,0222 còn mặt thật ở 0,9451–0,9999, tức mọi ngưỡng trong dải **0,05–0,94**
đều cho 100%/100%. Chọn **0,90** vì đó là giá trị **cao nhất** vẫn nằm dưới khung thật tệ
nhất đo được (0,9451, §12.1 khi ép tối 45%) — cao nhất trong vùng an toàn thì chặn được
nhiều nhất. Cách khung tấn công cao nhất 40 lần.

Accuracy tại ngưỡng tối ưu của chính nó: `0717` **90,47%**, `0140` **89,40%**. Các bản
MiniFASNetV2-SE công bố ngoài thường báo ~98% trên CelebA-Spoof, nhưng trên **split gốc**;
mirror ở §1 là bộ khác, `test` của nó 70,6% là tấn công, nên hai con số không đặt cạnh nhau
được. Khoảng cách vẫn đủ lớn để không bỏ qua.

### 12.5 Điểm số bám tỉ lệ crop, không bám tư thế — và train dạy nó thế

Tám khung điện thoại chụp bằng nút "Chụp khung này" của `live_demo.py`, đủ tư thế nghiêng
ngẩng cúi che, chấm bằng A0 `20260902-0140` ở ngưỡng 0,90. Cột `tight` là tỉ lệ mà **crop
sát mặt** thực sự đạt được: nhỏ hơn 1,00 nghĩa là ô vuông cắt ra **bé hơn chính hộp mặt**,
tức crop cắt cụt mặt.

| Khung | Điểm | `tight` | `wide` | Mặt (px) | Mặt / cạnh ngắn |
|---|---|---|---|---|---|
| 210043 | 0,0004 | **0,71** | 0,71 | 548 | 0,76 |
| 210309 | 0,0042 | **0,88** | 0,88 | 702 | 0,97 |
| 210133 | 0,1997 | 1,00 | 1,59 | 387 | 0,54 |
| 210051 | 0,5644 | **0,91** | 0,91 | 625 | 0,87 |
| 210124 | 0,6222 | **0,74** | 0,74 | 709 | 0,98 |
| 210317 | 0,7537 | 1,00 | 1,82 | 372 | 0,52 |
| 210059 | 0,9929 | 1,00 | 1,64 | 335 | 0,47 |
| 210115 | 0,9958 | 1,00 | 1,82 | 317 | 0,44 |

**Bốn khung có `tight` < 1,00 chiếm trọn bốn vị trí thấp nhất.** Không khung nào trong số
đó vượt 0,63; không khung nào có `tight` = 1,00 tụt xuống dưới 0,19. Tư thế thì trộn đều cả
hai nhóm, nên tư thế không giải thích được thứ tự này.

Bỏ dải đen letterbox đi rồi chấm lại (nguồn là ảnh dọc điện thoại nhồi vào khung ngang
1280×720, nội dung thật chỉ 507 px) làm **mọi khung tệ đi**, vì mất luôn phần phòng ngang:
`tight` tụt xuống 0,24–0,96 và điểm tụt theo xuống 0,008–0,08. Cùng một quy luật, đo lần
thứ hai trên 16 điểm.

### Train dạy đúng cái đó

Đếm `wide_scale` trên 10.000 bản ghi train. Vì `fitted_box` cắt cả hai view bằng cùng một
lượng phòng, `wide_scale` < 1,0 tương đương `tight` < 1,0:

| `wide_scale` | Tỉ lệ mẫu | Trong đó là mặt thật |
|---|---|---|
| **< 1,00** | 8,8% | **4,6%** |
| 1,00–1,50 | 34,4% | 28,3% |
| 1,50–2,00 | 33,5% | 46,5% |
| 2,00–2,70 | 22,7% | 36,4% |

| | Có `wide` < 1,0 |
|---|---|
| Mặt thật | **1,2%** |
| Tấn công | **12,8%** |

Trong tập train, crop bị cắt cụt **có xác suất là tấn công cao gấp 11 lần** là mặt thật.
Model học đúng thứ nó được dạy: **cắt cụt ⇒ tấn công**. Đây là tương quan giả trong dữ
liệu, không phải model hỏng — và nó nổ mỗi lần người dùng ngồi gần.

Ngưỡng không chữa được: đây không phải điểm số trôi vài phần nghìn quanh vạch, mà là hai
bậc độ lớn.

### Suy ra ngưỡng khoảng cách

Để `wide` với tới 2,7× thì cần `1,35 × mặt ≤` khoảng cách từ tâm mặt tới mép gần nhất. Mặt
đặt giữa khung cao 720 px cho **mặt ≤ 266 px**, tức **≤ 37% chiều cao khung**. Tám khung ở
trên nằm trong dải 44–98%: **không khung nào đủ xa**, kể cả hai khung chấm 0,99.

🔬 **n=8, một người, một buổi, một điện thoại.** Đủ để nói cơ chế, chưa đủ làm cổng nghiệm
thu.

---

## 13. Sinh lại shard bằng ô vuông trượt — kiểm nhận

Toàn bộ dữ liệu nhánh này dựng lại sau khi §12.5 chỉ ra crop cắt cụt mặt. Bốn phép kiểm
chạy trước khi tốn giờ GPU:

| Kiểm | Kết quả |
|---|---|
| CelebA-Spoof | **525.864** mặt, **0** ảnh hỏng, 13 GB |
| Số shard từng split | 210 / 30 / 24 — khớp bản cũ |
| `face_in_wide` có mặt | **42.000 / 42.000** bản ghi mẫu |
| NUAA + Axon | 5.110 + 989 mặt, **100%** bắt được mặt |

### 13.1 Đường tắt tỉ lệ crop đã đứt

Đo trên 14.000 bản ghi shard thật, qua đúng đường loader lúc train:

| | `P(spoof \| tỉ lệ < 1,0)` | Số mẫu live rơi vào đó |
|---|---|---|
| Trước augment | **0,9774** | 6 |
| **Sau augment** | **0,7009** | **694** |
| *Cơ sở (tỉ lệ spoof chung)* | *0,6595* | |

0,7009 so với cơ sở 0,6595 — tỉ lệ crop gần như hết mang thông tin về nhãn.

Ô vuông trượt cũng tự nó kéo tỉ lệ crop cắt cụt từ **8,8% xuống 1,87%**; phần còn lại là
những ảnh mà hộp mặt lớn hơn cạnh ngắn khung hình, và chúng không thể dựng nổi tỉ lệ 1,0.

### 13.2 Giá phải trả: reader chậm 31%, epoch dài thêm 23%

Ảnh wide lưu ở 224 px nên giải nén tốn gấp ba lần điểm ảnh. Đo cùng điều kiện, chỉ khác
bộ shard:

| Reader | 8 worker | 12 worker | 16 worker |
|---|---|---|---|
| Shard cũ (wide 128) | 1.946 ảnh/giây | 2.819 | — |
| Shard mới (wide 224) | 1.687 | **1.937** | 1.976 |

| Cấu hình | phút/epoch |
|---|---|
| Wide 128, 8 worker | **5,00** |
| Wide 224, 8 worker | 6,65 |
| **Wide 224, 12 worker** | **6,17** |

**Nghẽn là độ trễ I/O, không phải CPU.** GPU chạy ở 6% với 8 worker và 13% với 12; load
giữ ở 6,4 trên 20 nhân; `/mnt/e` đọc khối lớn tới 96,7 MB/s nên đĩa cũng không phải thủ
phạm. `tarfile` đọc nhiều lần nhỏ qua lớp drvfs, và thêm worker không rút ngắn được độ trễ
mỗi lần đọc — đó là vì sao 12 worker chỉ mua được 7% chứ không phải 15% như benchmark hứa.

Giữ 224 px chứ không hạ: `176 / 2,7 = 65 px`, dưới đầu vào 80 của model, nên crop 1,0×
sẽ phải phóng to — đúng điều mà 224 sinh ra để tránh. Đổi lại là **+1,2 giờ GPU** mỗi run.

### 13.3 Batch của student bị arm KD chặn trên

§3.7 cũ buộc hai arm dùng chung batch, nên batch phải là cái arm KD **chứa nổi**, không phải
cái arm nền thích. Đo channels-last trên card 4 GB:

| Batch | Arm nền | Arm KD | VRAM |
|---|---|---|---|
| 256 | 2.617 ảnh/giây | **không vừa** | — |
| 128 | — | **205** ảnh/giây | 2,70 GiB |
| **96** (đang dùng) | 1.735 | 630 | 0,72 / 2,03 GiB |

205 ảnh/giây ở batch 128 là **card đang phân trang chứ không phải đang tính**. Arm nền một
mình thì thích 256 hơn, nhưng lấy 256 là bảng đối chứng mất nghĩa.

`channels_last` cho **2.034 → 2.617** ảnh/giây, và **1.545 → 1.841** khi bước train mang
thêm EMA và grad clipping. Benchmark một bước đọc 1.841 ảnh/giây; epoch thật luôn chạy dưới
trần đó.

LR 0,02 là **scaling tuyến tính theo batch**: 0,05 ứng với 256, và bộ nhớ của arm KD kéo
batch xuống 96.

### 13.4 Batch và layout của teacher CDCN++

Đo channels-last trên card 4 GB:

| Batch | Ảnh/giây | VRAM |
|---|---|---|
| **96** (đang dùng) | 630 | 1,03 GiB |
| 192 | 629 | 2,05 GiB |

Batch lớn hơn **không mua được gì** mà tốn thêm một gigabyte. Ở 630 ảnh/giây, 420k bản ghi
là **11 phút mỗi epoch**, cả run dưới sáu giờ.

`channels_last` cho **515 → 630** ảnh/giây. Mọi convolution ở CDCN++ là 3×3 dày, đúng thứ
kernel channels-last của cudnn sinh ra để chạy.

Teacher là **đầu vào cố định của cả hai arm**, nên §3.7 cũ không ràng buộc batch của nó theo
batch của student.

---

## 14. A0 trên shard ô vuông trượt — được trên dữ liệu, mất trên camera

Run `20260905-0932_ad91c16_73074a`, 60 epoch, seed 42, 09:32 → 15:41 (6 giờ 09 phút).
EER val tốt nhất **0,1199** ở epoch 57, `best_metric = 0,11985`. Đường cong val:

```
ep 1  0,2249    ep 21  0,1832    ep 41  0,1498
ep 11 0,1961    ep 31  0,1626    ep 51  0,1358
                ep 43  0,1374    ep 57  0,1199
```

### 14.1 Trên dữ liệu: tốt hơn ở mọi mục

Hai bộ trọng số chấm lại trên **cùng shard mới, cùng đường code**, nên chênh lệch ở đây chỉ
đến từ trọng số:

| | `20260902-0140` | `20260905-0932` |
|---|---|---|
| val `test:0:10` EER | 0,1406 | **0,1199** |
| `test:10:` AUC | 0,9544 | **0,9658** |
| `test:10:` ACER | 0,1239 | **0,1063** |
| NUAA HTER | 0,1529 | **0,1329** |
| NUAA BPCER | 0,3046 | **0,2561** |

### 14.2 Trên 111 khung camera: tệ hơn ở mọi ngưỡng

Cùng bộ `phone_eval` của §12.2, 76 khung mặt thật và 35 khung tấn công:

| Ngưỡng | `0140` BPCER / APCER / **ACER** | `0932` BPCER / APCER / **ACER** |
|---|---|---|
| 0,50 | 0,0263 / 0,0857 / **0,0560** | 0,1447 / 0,8571 / **0,5009** |
| 0,90 | 0,2368 / 0,0286 / **0,1327** | 0,3684 / 0,3143 / **0,3414** |
| 0,99 | 0,2368 / 0,0286 / **0,1327** | 0,4079 / 0,0000 / **0,2039** |
| 0,997113 | 0,4474 / 0,0000 / **0,2237** | 0,5658 / 0,0000 / **0,2829** |

Ở 0,50 và 0,90 bộ mới thua **cả hai chiều cùng lúc** — không phải đánh đổi ngưỡng.

### 14.3 Nhóm nào hỏng, ở ngưỡng 0,90

| Nhóm | n | `0140` qua | `0932` qua | |
|---|---|---|---|---|
| `live_kho` mặt thật quay nghiêng | 12 | **12/12** | **0/12** | mất sạch |
| `live_xa` | 20 | 2/20 | 4/20 | |
| `live_gan` · `live_vua` · `live_rat_xa` | 44 | 44/44 | 44/44 | giữ |
| `attack_anh` ảnh thẻ trên màn hình | 12 | 0/12 | **6/12** | lọt một nửa |
| `attack_xa` màn hình ở xa | 20 | 0/20 | **4/20** | |
| `attack_gan` | 3 | 1/3 | 1/3 | |

`live_kho` đúng là nhóm sinh ra khiếu nại ban đầu — mặt thật quay nghiêng. Bộ mới từ chối
cả 12 khung, tức nó làm **nặng thêm** chính triệu chứng đang phải chữa.

### 14.4 Axon: mặt nạ và selfie

| Bộ | `0140` | `0932` |
|---|---|---|
| `selfies` BPCER | 0,2917 | 0,5000 |
| `3d_paper_mask` APCER | 0,2778 | 0,3576 |
| `latex_mask` APCER | 0,4000 | 0,4750 |
| `textile_3d_mask` APCER | 0,4239 | 0,4620 |
| `silicone_mask` APCER | 0,4886 | 0,4205 |
| `wrapped_3d_paper` APCER | 0,2000 | 0,1625 |
| `cutout` APCER | 0,0750 | 0,0583 |
| `replay_mobile` APCER | 0,0250 | 0,0375 |
| `replay_display` APCER | 0,0889 | 0,0889 |

Một nửa selfie thật bị từ chối, và mặt nạ vốn đã lọt gần một nửa thì lọt thêm.

### 14.5 Tám khung chụp tay

Chấm lại bằng hình học crop mới, nên điểm khác con số nằm trong tên file:

| Khung | tỉ lệ đạt | `0140` | `0932` |
|---|---|---|---|
| 210043 | 0,705 | 0,9904 | 0,9861 |
| 210051 | 0,911 | 0,6650 | 0,9989 |
| 210059 | 1,000 / 1,636 | 0,9964 | 0,8823 |
| 210115 | 1,000 / 1,816 | 0,9817 | 1,0000 |
| 210124 | 0,740 | 0,9395 | **0,0641** |
| 210133 | 0,999 / 1,590 | 0,3052 | 0,9851 |
| 210309 | 0,881 | 0,1464 | 0,9885 |
| 210317 | 0,998 / 1,824 | 0,7883 | 0,9983 |

Qua ngưỡng 0,90: `0140` 4/8, `0932` 6/8. 🔬 **n=8 và cả tám đều là mặt thật**, nên bảng này
không nói được gì về tấn công — nó chỉ mâu thuẫn bề mặt với §14.3, không bác được §14.3.

### 14.6 Đọc hai bộ số

Bộ mới thắng trên CelebA-Spoof và NUAA, thua trên khung camera. Hai kết quả không mâu thuẫn
vì chúng đo hai thứ khác nhau, và bộ 111 khung mới là bộ gần miền triển khai hơn.

🔬 **Giả thuyết chưa kiểm**: `crop_scale_range: [0.7, 2.7]` ở §13.1 cắt được đường tắt tỉ
lệ, nhưng dải rộng như vậy có thể đồng thời dạy model bỏ qua bối cảnh quanh mặt. Trên
CelebA-Spoof vân in và moiré đủ để phân biệt; trên khung điện thoại ở cự ly này thứ tố cáo
`attack_anh` lại là viền màn hình và khung trình duyệt — nằm đúng phần bối cảnh đó. Kiểm
được bằng một run A0 thu hẹp dải, mọi điều kiện khác giữ nguyên.

**Chưa chốt A0.** Bảng đối chứng §3.7 cũ chỉ có nghĩa khi arm nền dùng được, mà một nửa
`attack_anh` lọt ở ngưỡng 0,90 thì chưa.

---

## 15. Vì sao A0 hỏng: augment một chiều không có cổng

§14.6 đặt giả thuyết rằng dải `[0.7, 2.7]` dạy model bỏ qua bối cảnh. Đo xong thì cơ chế
khác với giả thuyết, và sắc hơn.

### 15.1 Phép cắt chỉ thu nhỏ được, nên nó dời phân bố chứ không mở rộng

`crop_scale` không thể bịa thêm phần khung hình ảnh gốc không chứa — nó chỉ cắt bớt. Rút
đều trong `[0.7, 2.7]` khi tỉ lệ lưu sẵn có trung vị 1,91 nghĩa là gần như mọi lần rút đều
làm hẹp lại. Đo trên 4.000 bản ghi qua đúng loader lúc train:

| | Train (có augment) | Val / kiosk |
|---|---|---|
| `wide_scale` trung vị | **1,44** | 1,91 |
| \|tight − wide\| trung bình | **31,4** | 57,2 |
| Mẫu có wide không rộng hơn tight | **17,7%** | 2,4% |

Nhánh wide mất 45% lượng thông tin phân biệt nó với nhánh tight, và gần một mẫu trên năm
thì hai nhánh nhìn cùng một cảnh. Nhìn ảnh dựng ra thì thấy thẳng: ô val còn cả người, cả
tường, cả chữ trên nền; ô train hai bên gần như trùng nhau.

### 15.2 Lỗi thật là thiếu cổng xác suất, không phải sai dải

Quét toàn bộ augment của nhánh, kiểm xem trung vị của val có nằm trong dải p10–p90 của
train không — tức tập train có còn chứa điều kiện lúc suy luận không:

| Đại lượng | val trung vị | train p10 | train p90 | Val còn nằm trong? |
|---|---|---|---|---|
| Độ sáng | 123,0 | 78,0 | 161,3 | có, ở giữa |
| Độ tương phản | 54,3 | 29,2 | 62,1 | có |
| Độ nét | 13,9 | 6,5 | 21,4 | có, ở giữa |
| Tỉ lệ crop | 1,91 | 0,90 | 2,17 | **sát mép trên** |
| \|tight − wide\| | 57,9 | 3,5 | 58,5 | **sát mép trên** |

Augment quang học và augment nén đều có cổng `p = 0,5`, nên mẫu sạch vẫn nằm trong tập
train và val rơi vào giữa. **Tỉ lệ crop là phép duy nhất áp cho 100% mẫu** — không cổng — và
nó là phép duy nhất đẩy điều kiện kiosk ra vùng đuôi.

Tính thẳng phân vị mà điều kiện kiosk rơi vào bên trong phân bố train:

| Chính sách | Phân vị của \|tight − wide\| | Phân vị của tỉ lệ |
|---|---|---|
| `uniform [0.7, 2.7]`, không cổng | **74,3** | **80,6** |
| `p = 0,15` trong `[0.7, 1.2]` | 57,8 | 57,8 |

Chỉ khoảng một phần tư số mẫu train có đủ ngữ cảnh như một khung kiosk điển hình. Bài học
tổng quát: **augment một chiều bắt buộc phải có cổng**, nếu không nó dời tập train khỏi
điều kiện vận hành thay vì bao lấy điều kiện đó.

### 15.3 Quét tỉ lệ lúc suy luận — bằng chứng nhánh wide chưa học được gì

Chấm 111 khung camera trong khi đổi tỉ lệ dựng nhánh wide:

| wide | `0140` ACER | `0932` ACER |
|---|---|---|
| 1,0 | 0,5137 | 0,3658 |
| 1,4 | 0,2429 | 0,6611 |
| 1,8 | 0,4316 | 0,6006 |
| 2,2 | 0,2776 | 0,4015 |
| **2,7** | **0,1327** | 0,3414 |

`0140` có đỉnh rõ tại 2,7 — đúng tỉ lệ nó được train, tức nó *có* dùng bối cảnh. `0932`
không có đỉnh ở đâu cả, kể cả tại 1,4 là trung vị nó quen. Bỏ đói nhánh wide không chỉ dời
điểm vận hành mà làm nhánh đó không học được gì; đưa tỉ lệ nào vào cũng vậy.

### 15.4 Chính sách đã chốt

Đo bốn chính sách trên 6.000 bản ghi train. Cơ sở `P(spoof)` = 0,6588:

| Chính sách | \|t − w\| | `P(spoof \| < 1,0)` | live < 1,0 |
|---|---|---|---|
| Tắt hẳn | 57,7 | 0,9690 | 4 |
| `uniform [0.7, 2.7]` | 42,0 | 0,6780 | 323 |
| **`p=0,15` trong `[0.7, 1.2]`** | **50,9** | **0,7186** | **188** |
| `p=0,15` + rung nhẹ ×`[0.85, 1.0]` | 47,5 | 0,7059 | 230 |

Giữ 88% ngữ cảnh so với bản không augment mà vẫn kéo đường tắt từ 0,969 về 0,719. Tắt hẳn
thì đường tắt quay lại nguyên vẹn, và **bốn trong tám khung chụp tay** nằm dưới 1,0
(0,705 · 0,740 · 0,881 · 0,911) nên triệu chứng cũ sẽ tái phát.

🔬 Chưa có gì chứng minh chính sách này chữa được 111 khung. Nó chỉ đưa thống kê ngữ cảnh
về sát cấu hình đã biết là tốt; bằng chứng thật chỉ có sau khi train xong.

---

## 16. A0 sau khi có cổng — 5/6 mốc đạt

Run `20260905-1740_865b5d0_64c387`, 60 epoch, seed 42, 17:40 → 00:16 (6 giờ 36 phút).
EER val tốt nhất **0,1297** ở epoch 59, tức chính epoch cuối — đuôi cosine còn giảm tới lúc
hết lịch. Sáu mốc dưới đây chốt **trước** khi thấy kết quả.

### 16.1 Bảng mốc

| # | Mốc | Kết quả | |
|---|---|---|---|
| 1 | `live_kho` mặt thật xoay nghiêng 12/12 @0,90 | **12/12** | ✅ |
| 2 | `attack_anh` ảnh thẻ trên màn hình 0/12 lọt | **0/12** | ✅ |
| 3 | ACER 111 khung @0,90 ≤ 0,133 | **0,1184** | ✅ |
| 4 | Axon `replay_*` APCER ≤ 0,09 | **0,0889 / 0,0125** | ✅ |
| 5 | Axon `selfies` BPCER ≤ 0,29 | **0,4167** | ❌ |
| 6 | EER val ≤ 0,14 | **0,1297** | ✅ |

### 16.2 Ba bộ trọng số trên 111 khung camera

> **Đo ở crop 80×80, hai backbone.** Bản đang deploy là một backbone ở **81×81**; số của nó
> ở §31 và §33. Hai bộ số không so thẳng với nhau được.

| Ngưỡng | | `0140` cũ | `0932` không cổng | **`1740` có cổng** |
|---|---|---|---|---|
| 0,50 | BPCER / APCER / **ACER** | 0,0263 / 0,0857 / **0,0560** | 0,1447 / 0,8571 / **0,5009** | 0,1316 / 0,1714 / **0,1515** |
| **0,90** | BPCER / APCER / **ACER** | 0,2368 / 0,0286 / **0,1327** | 0,3684 / 0,3143 / **0,3414** | 0,2368 / **0,0000** / **0,1184** |
| 0,99 | BPCER / APCER / **ACER** | 0,2500 / 0,0286 / **0,1393** | 0,4079 / 0,0000 / **0,2039** | 0,2500 / 0,0000 / **0,1250** |

Ở 0,90 bộ vá **trội hơn `0140` theo nghĩa chặt**: cùng tỉ lệ từ chối mặt thật, mà không đòn
tấn công nào lọt. Ở 0,50 thì `0140` vẫn hơn — điểm vận hành quyết định câu trả lời.

### 16.3 Nhóm nào đổi

| Nhóm | n | `0140` | `0932` | **`1740`** |
|---|---|---|---|---|
| `live_kho` mặt thật nghiêng | 12 | 12/12 | **0/12** | **12/12** |
| `live_gan` · `live_vua` · `live_rat_xa` | 44 | 44/44 | 44/44 | 44/44 |
| `live_xa` | 20 | 2/20 | 4/20 | 2/20 |
| `attack_anh` | 12 | 0/12 | **6/12** | **0/12** |
| `attack_xa` | 20 | 0/20 | 4/20 | **0/20** |
| `attack_gan` | 3 | 1/3 | 1/3 | **0/3** |

`live_kho` quay lại 12/12 và `attack_gan` lần đầu sạch 0/3 — lỗ §12.3 đóng lại. Chẩn đoán
§15 được xác nhận: cổng xác suất là thứ thiếu, không phải dải sai.

### 16.4 Trên dữ liệu và khác miền

| | `0140` | `0932` | **`1740`** |
|---|---|---|---|
| val `test:0:10` EER | 0,1406 | **0,1199** | 0,1297 |
| `test:10:` ACER | 0,1239 | **0,1063** | 0,1159 |
| NUAA HTER | 0,1529 | 0,1329 | **0,0764** |
| NUAA BPCER | 0,3046 | 0,2561 | **0,1356** |
| Axon `selfies` BPCER | **0,2917** | 0,5000 | 0,4167 |
| Axon `replay_display` APCER | 0,0889 | 0,0889 | 0,0889 |
| Axon `replay_mobile` APCER | 0,0250 | 0,0375 | **0,0125** |

NUAA HTER giảm một nửa và BPCER giảm từ 30% xuống 14% — chuyển miền tốt hơn hẳn cả hai bộ
trước. Đây là bằng chứng độc lập với 111 khung.

### 16.5 Mốc 5 trượt, nhưng bộ đo quá nhỏ để kết luận

`selfies` có **n = 24**. BPCER 0,4167 là 10/24, mốc 0,2917 là 7/24 — chênh đúng **ba khung**.
Độ lệch chuẩn nhị thức ở n=24, p=0,29 là 0,093, nên khoảng cách này là 1,34σ: không phân
biệt được với nhiễu. 🔬 **Ghi là trượt vì mốc đặt trước là trượt**, không diễn giải lại thành
đạt; nhưng cũng không đủ cơ sở để nói bộ vá kém hơn ở chuyển miền — NUAA, n=5.110, nói ngược
lại rõ ràng.

### 16.6 Hai chỗ chưa mượt

**`live_xa` vẫn 2/20.** Không bộ nào qua được, kể cả `0932`. Bản vá không đụng tới: mặt ở xa
thì kết cấu không đủ phân giải để đọc, đây là hạn chế của crop 80 px chứ không phải augment.

**Tám khung chụp tay chỉ 2/8 qua @0,90**, so với 4/8 của `0140`:

| Khung | `0140` | `0932` | `1740` |
|---|---|---|---|
| 210115 | 0,9817 | 1,0000 | **0,9999** |
| 210309 | 0,1464 | 0,9885 | **0,9972** |
| 210124 | 0,9395 | 0,0641 | 0,8959 |
| 210043 | 0,9904 | 0,9861 | 0,8949 |
| 210051 | 0,6650 | 0,9989 | 0,8283 |
| 210059 | 0,9964 | 0,8823 | 0,6948 |
| 210317 | 0,7883 | 0,9983 | 0,4820 |
| 210133 | 0,3052 | 0,9851 | **0,0271** |

Bốn khung nằm trong dải 0,83–0,90, nên ngưỡng 0,80 cho 5/8. 🔬 **n=8, cả tám là mặt thật**,
không có khung tấn công nào để cân — bảng này không tự nó chọn được ngưỡng. Nó nói rằng
ngưỡng tối ưu trên 111 khung chưa chắc tối ưu ở cự ly gần, và đó là câu hỏi chỉ tập tự thu
bằng OV5640 trả lời được.

### 16.7 Chốt

A0 dùng được: 5/6 mốc đạt, mốc trượt duy nhất nằm trên bộ 24 mẫu. Bộ trọng số
`20260905-1740_865b5d0_64c387` là arm nền cho bảng đối chứng §3.7 cũ. Ngưỡng vận hành tạm đặt
**0,90**; nó chưa phải ngưỡng nghiệm thu vì chưa đo trên miền thiết bị.

---

## 17. Sinh lại shard bằng hộp detector — kiểm nhận

Shard cũ cắt theo cột `Bbox` của CelebA-Spoof, còn kiosk chỉ có hộp YuNet. §15 và §16 đã
vá phía augment; mục này vá phía dữ liệu và nghiệm thu trước khi tiêu 6,5 giờ GPU.

### 17.1 Số lượng — mọi con số tự khớp

`523.370` mặt từ 167 shard parquet, `0` ảnh không giải mã được, `2.494` ảnh detector không
thấy mặt.

| Split | Hộp chú thích | Hộp detector | Mất | Tỉ lệ |
|---|---|---|---|---|
| train | 419.935 | 417.816 | 2.119 | 0,505% |
| valid | 46.738 | 46.482 | 256 | 0,548% |
| test | 59.191 | 59.072 | 119 | 0,201% |
| **Tổng** | **525.864** | **523.370** | **2.494** | **0,474%** |

2.494 khớp đúng con số builder tự báo, nên không có bản ghi nào rơi vì lý do khác.

### 17.2 Hai hộp lệch nhau bao nhiêu

Đo trên 8.782 bản ghi ghép cặp theo tên, chỉ lấy bản ghi bị khung hình cắt cụt ở **cả hai**
bản dựng — ở đó `wide_scale` là `min(W,H)/cạnh mặt` với cùng một ảnh, nên thương của hai
bên khử sạch phần còn lại:

| | p10 | p50 | p90 |
|---|---|---|---|
| Cạnh hộp detector / cạnh hộp chú thích | 0,939 | **1,029** | 1,124 |

**77,4%** số hộp lệch quá 2%. Đây là độ lệch hệ thống nằm trên gần ba phần tư số crop model
từng học, trong khi §16 đã đo rằng xê dịch 2% làm mất 15% số khung mặt thật.

`face_in_wide` **không** dùng được cho phép đo này: nó chuẩn hoá theo cạnh crop, mà cạnh
crop lại tỉ lệ với chính cạnh mặt, nên tỉ lệ đo bằng nó ra 1,011 — gần như mù với thứ cần đo.

| `wide_scale` | Hộp chú thích | Hộp detector |
|---|---|---|
| p50 | 2,034 | 1,943 |
| Tỉ lệ chạm trần 2,7× | 25,3% | 22,2% |

Hộp to hơn thì trần hình học chặn sớm hơn, đúng như §13 dự đoán.

### 17.3 Bỏ ảnh không thấy mặt có làm lệch cân bằng nhãn không

Không. Đây là rủi ro phải loại trước khi tin `live_weight`, vì detector trượt lệch một lớp
sẽ âm thầm làm sai trọng số mất mát.

| Tỉ lệ spoof/live | Hộp chú thích | Hộp detector |
|---|---|---|
| train | 1,884 | **1,877** |
| test | 2,628 | 2,598 |

`live_weight = 1,97` giữ nguyên. Nó vốn đã lệch ~5% so với 1,88 từ trước; sửa lúc này sẽ
thêm một điều kiện thay đổi và làm bảng đối chứng với `0057` mất nghĩa (KẾ HOẠCH §4.2).

> Quyết định này **hết hiệu lực từ §26** (11/09): pool không còn là CelebA-Spoof một mình nên
> tỉ lệ mà trọng số nghịch đảo đã khác, và bảng đối chứng với `0057` vốn đã đứt ở trục dữ liệu.

### 17.4 Cổng crop-scale bắn đúng tỉ lệ, và mù nhãn

Kiểm lại trên shard mới, 12.000 mẫu mỗi chế độ. Tỉ lệ bản ghi rơi vào `[0,7; 1,2]`:

| | Tự nhiên | Dự đoán ở cổng 0,15 | Đo được |
|---|---|---|---|
| live | 0,0239 | 0,1703 | **0,1669** |
| spoof | 0,1127 | 0,2458 | **0,2446** |

Sai số 0,002 trên cả hai lớp. Cổng rút từ **một** phân phối cho cả hai, nên nó không nhân
thêm phần chênh sẵn có của nguồn — dữ liệu nguồn vốn đã cho spoof khả năng nằm dưới 1,2×
cao gấp 4,7 lần, và cổng kéo tỉ số đó xuống 1,47.

### 17.5 Tốc độ dựng

Bản đầu chạy **22 ảnh/giây** trong khi detector một mình đạt 101. Nguyên nhân đo được: giải
mã PNG 9,8 ms và forward 9,9 ms **cùng chạy nối tiếp trên tiến trình chính**, 8 worker mã
hoá ngồi không. Tách bước letterbox cho pool và gộp forward theo lô 256 đưa lên **178 bản
ghi/giây** khi chạy dài — toàn bộ 523 nghìn mặt hết 45 phút thay vì 6,5 giờ.

Con số 69 ảnh/giây benchmark trên 2.000 dòng thấp hơn thực tế vì gánh cả thời gian nạp
model và khởi động CUDA.

---

## 18. Hộp lệch 5% làm sập điểm — viền đen thì không

Trên bộ 111 khung, toàn bộ 18 khung live trượt của `0140` nằm gọn trong một nhóm:

| Nhóm | Mặt (px) | Chỗ còn cho context | Qua @0,90 |
|---|---|---|---|
| `live_rat_xa` | 163 | 3,11× | **20/20** |
| `live_xa` | 216 | 2,35× | **2/20** |

Mặt `live_xa` **to hơn** mà lại trượt, nên không phải chuyện khoảng cách.

### 18.1 Phép thử tách một biến

Mỗi khung chạy qua đúng một xử lý, giữ nguyên mọi thứ còn lại. `0140`, 20 khung mỗi nhóm:

| Xử lý | `live_rat_xa` | `live_xa` |
|---|---|---|
| Nguyên khung (còn viền đen) | 0,999 · **100%** qua | 0,756 · 10% qua |
| Bỏ viền đen, không làm gì thêm | 0,523 · **0%** qua | 0,899 · 50% qua |

Bỏ viền đen **phá sập** nhóm đang qua sạch, nhưng lại **cứu** nhóm đang trượt. Hai chiều
ngược nhau nên viền đen không thể là biến giải thích.

### 18.2 Cái thật sự đổi là cái hộp

Đo trên 8 khung `live_rat_xa`, so hộp trước và sau khi bỏ viền:

| | Trung vị |
|---|---|
| Điểm đen trong crop wide, **cả hai bên** | **0,0000** |
| Cạnh hộp sau / trước | **0,950** |
| Tâm hộp xê dịch, theo cạnh mặt | **0,028** |
| Điểm | 0,999 → **0,523** |

Crop **không chứa một điểm đen nào** ở cả hai phía của phép so. Thứ duy nhất đổi là hộp:
nhỏ đi 5%, tâm lệch 2,8%. Bỏ viền làm đổi tỉ lệ khung 16:9 thành ~5:7, detector letterbox
khác đi, và hộp nó trả về lệch đi chừng đó.

**Đây là bằng chứng nhân quả sạch nhất cho §17 và cho augment dịch chuyển**: model sập vì
hộp rung vài phần trăm, đúng lượng mà §17.2 đo được giữa hộp chú thích và hộp detector
(trung vị 1,029, 77,4% lệch quá 2%).

Nhóm `live_xa` thì crop wide có **23,2%** điểm đen và ngồi ở 0,756, trong khi nhóm không
đen ngồi ở 0,999 — viền đen vẫn có hại, chỉ là hại ít hơn hẳn so với hộp lệch.

### 18.3 Hệ quả cho `cam_bridge`

Bản cắt viền trong `cam_bridge.py` bỏ được 23,2% điểm đen kia, nhưng đồng thời đổi tỉ lệ
khung và làm lệch **mọi** hộp chừng 5% — đúng lượng vừa làm sập 0,999 → 0,523. Nó là một
đánh đổi, không phải một bản vá thuần tuý, và chỉ có lợi khi model đã chịu được hộp rung.
Phải đo lại sau khi có model train bằng hộp detector; chưa chốt.

---

## 19. Còn nợ

- **Tập tự thu bằng OV5640** (KẾ HOẠCH §1.2, ≥500 ảnh mỗi loại). Phần cứng đã sẵn sàng và
  đường lấy ảnh đã thông; chỉ còn khâu ngồi thu. Đây là thứ chặn ba câu hỏi cùng lúc: giả
  thuyết tư thế, ngưỡng vận hành thật, và cổng nghiệm thu đo trên miền thiết bị.
- **Teacher CDCN++ chưa train lại** trên shard mới với augment đã vá — thứ chặn arm A3.
- **Mọi số ở §5, §6, §9–§12 đo trên hình học crop cũ** nên chỉ còn giá trị lịch sử: shard
  đã sinh lại ở §13. Thứ tự còn lại là A0 dùng được → teacher → A3 → điền §5 → ADR.
- **Teacher chưa train lại** trên crop mới. Nó không cần sửa code — `boxes()` đã tham số
  hoá theo tỉ lệ thật và xử lý đúng cả vùng dưới 1,0 (tỉ lệ mặt bão hoà ở 1,000, `ref mean`
  tăng đơn điệu 0,0585 → 0,6255) — nhưng nó đọc cùng shard nên cùng phải chạy lại. Chỉ
  chặn A3, không chặn A0.
- **Ngưỡng 0,997355 phải đo lại.** Trên 51 khung, 0,992728 cho 100%/100%; nhưng đó là
  ngưỡng khớp trên chính bộ đó, và bộ đó có 51 khung.
- **A0 chưa có bản đối chứng tắt augment nén.** Đã đo rằng nó không phá hỏng gì, nhưng
  chưa đo rằng nó giúp. Muốn chắc thì cần một run A0 với `recompress_probability: 0`.
- **Run `20260906-0944` gộp ba thay đổi** so với `0057`: hộp detector (§17), augment dịch
  chuyển, và phơi sáng đối xứng. Kết quả — tốt lên hay xấu đi — đều không quy được cho
  thay đổi nào. Tách sạch tốn ba run nữa, khoảng 19,5 giờ; chỉ làm nếu con số bắt buộc.
- UniqueData live + replay: hai bộ khác miền còn lại chưa chấm, cả hai là video nên cần
  giải khung hình như Axon.
- `export_soft_target.py`, `postproc/preproc.py`, `postproc/emit_golden.py`, `quant.py`,
  `README.md` — §4.4 đã khai, chưa viết.
- Thang lượng tử hoá §3.7.

---

## 20. Lệnh chấm bộ 111 khung nằm trong repo — kiểm nhận

Mọi bảng trên bộ `phone_eval` ở §12, §14, §16 chấm bằng script tạm đã mất. Từ 11/09 `eval.py`
có chế độ `--frames`: đi qua detector, lấy hộp lớn nhất, cắt hai crop bằng `fitted_box` với
vòng JPEG q95 y như shard, chấm ở ba ngưỡng 0,50 / 0,90 / 0,99 và in số qua/chặn theo thư mục:

```bash
cd ml && .venv/bin/python -m facepipe.tasks.antispoof.eval \
  --run artifacts/antispoof/runs/<run> \
  --frames /mnt/e/face-attendance-data/interim/antispoof/phone_eval \
  --detector artifacts/detection/runs/20260831-1616_cc931df_36fbea/ckpt/best.pth
```

Kiểm nhận: bản `1740` không nạp được vào code hiện tại (PReLU, 80 px, `MEAN` đã bỏ), nên
chạy cùng vòng chấm đó trên worktree của commit `865b5d0`. Kết quả **trùng từng số** với §16.2
và §16.3: @0,50 BPCER 0,1316 / APCER 0,1714 / ACER 0,1515 · @0,90 0,2368 / 0,0000 / **0,1184** ·
@0,99 0,2500 / 0,0000 / 0,1250; `live_kho` 12/12, `live_xa` 2/20, `attack_anh` 0/12 lọt,
`attack_gan` 0/3 lọt ở 0,90. Run mới `20260909-1116` (ReLU, 81 px) chấm bằng đúng lệnh trên
khi train xong, và so thẳng với bảng §16.2.

---

## 21. Run ReLU 81 px chấm xong 60 epoch — chưa thay được `1740`

Chuỗi resume `20260910-0947` → `1043` → `1538` → `20260911-1112_a3fd8e1_526ccc` chạy hết
60 epoch lúc 14:00 ngày 11/09. Val trên mirror CelebA-Spoof đi xuống đều tới epoch cuối:

| epoch | 37 | 39 | 53 | 55 | 57 | **59** |
|---|---|---|---|---|---|---|
| val EER | 0,1604 | 0,1561 | 0,1584 | 0,1554 | 0,1535 | **0,1526** |
| val AUC | 0,9277 | 0,9306 | 0,9333 | 0,9351 | 0,9361 | **0,9363** |

`best.pth` là epoch 59. Chấm bộ 111 khung bằng đúng lệnh §20:

| Ngưỡng | | epoch 37 | **epoch 59** | `1740` (§16.2) |
|---|---|---|---|---|
| 0,50 | BPCER / APCER / **ACER** | 0,6711 / 0,0286 / **0,3498** | 0,4342 / 0,0286 / **0,2314** | 0,1316 / 0,1714 / **0,1515** |
| **0,90** | BPCER / APCER / **ACER** | 0,8289 / 0,0000 / **0,4145** | 0,6842 / 0,0000 / **0,3421** | 0,2368 / 0,0000 / **0,1184** |
| 0,99 | BPCER / APCER / **ACER** | 1,0000 / 0,0000 / **0,5000** | 0,8421 / 0,0000 / **0,4211** | 0,2500 / 0,0000 / **0,1250** |
| | EER / AUC | 0,4523 / 0,6289 | **0,1712 / 0,8917** | — |

**Chưa đạt.** Ở điểm vận hành 0,90 bản mới chặn sạch mọi đòn tấn công nhưng **từ chối 68%
mặt thật** (BPCER 0,6842 so với 0,2368 của `1740`), tức ACER gấp **2,9 lần**. Theo §4.2 của
`CLAUDE.md`, model chọn theo số trên miền thiết bị chứ không theo val, nên run này **không
thay được gì** — và cũng chưa có gì để thay: `firmware/models/antispoof/` rỗng,
`contracts/models.lock.json` không có dòng antispoof, còn `1740` thì §20 đã ghi là không nạp
được vào code hiện tại (PReLU, 80 px, `MEAN` đã bỏ).

**Nhóm nào hỏng** — ở ngưỡng 0,90, kèm cỡ mặt đo bằng chính detector:

| Nhóm | n | cạnh mặt (px) | epoch 37 | **epoch 59** |
|---|---|---|---|---|
| `live_gan` | 12 | 686–700 | 12/12 | **12/12** |
| `live_vua` | 12 | **347–350** | 0/12 | **0/12** |
| `live_kho` | 12 | 316–319 | 0/12 | **11/12** |
| `live_xa` | 20 | 202–234 | 1/20 | **1/20** |
| `live_rat_xa` | 20 | 162–164 | 0/20 | **0/20** |
| ba nhóm tấn công | 35 | 117–2026 | 34/35 chặn | **35/35 chặn** |

**Không khung nào nằm ngoài miền phục vụ, và cỡ mặt không giải thích được kiểu hỏng.** Cạnh
nhỏ nhất trong cả bộ là 117 px, trên cả cổng recog 113 px lẫn cổng spoof 81 px của §3, nên
`--min-face-px 113` không rơi khung nào và ACER ở trên không phải chấm nhầm vào những khung
kiosk vốn loại ở bước `FACE_SMALL`. Quan trọng hơn: `live_vua` **347 px rớt sạch 0/12** trong
khi `live_kho` 316 px qua 12/12 và `live_xa` 218 px qua 17/20 ở ngưỡng 0,50 — **nhỏ hơn mà
lại qua**. Giới hạn phân giải thì phải đơn điệu theo cỡ; cái này không đơn điệu, nên nguyên
nhân nằm ở điều kiện chụp của từng nhóm chứ không ở khoảng cách.

Công thức `side ≈ 47,7/d` của §3 dựng cho OV5640 ở HVGA nên **không quy được px của bộ này
ra mét**: `phone_eval` chụp bằng điện thoại, khác độ phân giải và góc nhìn. Quy được là px
tuyệt đối, và px tuyệt đối thì đủ ở mọi nhóm.

**Nhưng hướng đi đúng, chỉ là chưa tới.** 23 epoch cuối kéo EER trên miền thiết bị từ
**0,4523 xuống 0,1712** và AUC từ 0,6289 lên 0,8917, trong khi val gần như đứng yên
(0,1604 → 0,1526). Nghĩa là model vẫn đang học đặc trưng tổng quát chứ không phải học thuộc
val, và lịch 60 epoch **hết trước khi đường cong phẳng**. `live_kho` đi từ 0/12 lên 11/12
trong đúng 23 epoch đó là bằng chứng rõ nhất.

Hai đường tiếp, chưa chọn: kéo dài lịch train quá 60 epoch trên đúng cấu hình này (~2,5 giờ
mỗi 23 epoch, rẻ, và số liệu đang ủng hộ), hoặc đi theo kết luận của ADR 0002 là **thu dữ
liệu bằng chính OV5640** (E3-T8) vì khoảng cách đo được nằm ở miền dữ liệu.

---

## 22. Vì sao `live_vua` rớt: nhánh wide phân loại căn phòng — đo 11/09

Từ §21: `live_vua` 347 px rớt 0/12 trong khi `live_kho` 316 px qua 12/12, tức không phải
khoảng cách. Chấm từng khung với các view bị cắt bỏ, model epoch 59, CPU:

| Nhóm | full (tight+wide) | **tight+tight** | wide+wide | tight+xám |
|---|---|---|---|---|
| `live_vua` | 0,20 | **0,98** | **0,01** | 0,15 |
| `live_rat_xa` | 0,36 | **0,83** | **0,04** | 0,12 |
| `live_xa` | 0,72 | 0,53 | 0,33 | 0,05 |
| `live_kho` | 0,94 | 0,90 | 0,84 | 0,03 |
| `live_gan` | 0,99 | 1,00 | 0,99 | 0,64 |
| `attack_anh` | 0,25 | 0,35 | **0,77** | 0,02 |
| `attack_xa` | 0,14 | 0,17 | **0,65** | 0,03 |

Hai điều đọc ra ngay. Với mặt thật, **view wide là thứ kéo điểm xuống**: `live_vua` nhìn
mặt không thì 0,98, nhìn nền không thì 0,01. Với tấn công thì ngược lại, **view tight mới
mang tín hiệu**: `attack_xa` nhìn mặt không vẫn bị chặn (0,17), nhìn nền không thì lọt
(0,65). Nghĩa là nhánh tight làm đúng việc; nhánh wide đang phán theo nền.

### 22.1 Nhân quả: đổi nền là đổi kết luận

Cùng khung 006 của mỗi nhóm, giữ nguyên view tight, chỉ đổi phần nền của view wide:

| Thao tác trên nền wide | `live_vua` | `live_rat_xa` | `live_kho` |
|---|---|---|---|
| Nguyên bản | 0,211 | 0,354 | 0,972 |
| Làm mờ Gauss r24, giữ vành 1,3× | **0,784** | **0,973** | 0,958 |
| Phẳng màu tường, mép sắc | 0,004 | 0,025 | **0,006** |
| Phẳng màu gỗ, mép sắc | 0,009 | 0,005 | 0,037 |
| Mặt nhóm này ghép lên nền `live_kho` | **0,803** | **0,953** | — |
| Mặt `live_kho` ghép lên nền `live_vua` | — | — | **0,221** |
| Mặt `live_xa` ghép lên nền `live_vua` | 0,252 | | |

Nền của `live_vua` và `live_rat_xa` là **cánh cửa gỗ nan dọc màu nâu đậm, viền thẳng**;
nền của `live_kho` và `live_xa` chủ yếu là tường trắng. Nền phẳng có mép cắt sắc hạ cả
`live_kho` xuống 0,006: một hình vuông sắc quanh mặt chính là dấu "ảnh cắt dán".

### 22.2 Không sửa được ở suy luận

Quét tỉ lệ wide trên cả bộ, ngưỡng 0,90:

| wide | BPCER | APCER | ACER | `live_kho` | `live_vua` | `live_rat_xa` | `live_xa` |
|---|---|---|---|---|---|---|---|
| 1,0× | 0,5658 | 0,0000 | 0,2829 | 6/12 | 12/12 | 2/20 | 1/20 |
| 1,4× | 0,3553 | 0,0571 | 0,2062 | 0/12 | 12/12 | 20/20 | 5/20 |
| 1,8× | 0,7500 | 0,0286 | 0,3893 | 4/12 | 0/12 | 1/20 | 2/20 |
| 2,2× | 0,6711 | 0,0000 | 0,3355 | 12/12 | 0/12 | 0/20 | 1/20 |
| 2,7× | 0,6842 | 0,0000 | 0,3421 | 11/12 | 0/12 | 0/20 | 1/20 |

Không mốc nào giữ được cả năm nhóm mặt thật; 1,4× cứu `live_vua` và `live_rat_xa` nhưng
giết `live_kho` và cho tấn công lọt. Mờ nền lúc suy luận trên cả bộ (giữ vành 1,0–1,6×, r12–24)
chỉ kéo ACER từ 0,3421 xuống 0,2763–0,3026, `live_vua` vẫn 0–3/12. Nhánh wide **giòn**, không
có tiền xử lý nào ổn định được nó.

### 22.3 Model học điều đó từ đâu

Mở 20 view wide đầu của shard train: mẫu tấn công là người **cầm ảnh in hay điện thoại trong
phòng thường** — trần ô, cửa, tường, tay; mẫu thật là **ảnh sự kiện của người nổi tiếng** —
phông studio, banner tài trợ, bokeh. Thống kê nền ngoài hộp mặt trên 1.950 mẫu đầu không
tách bằng độ sáng hay mật độ cạnh (thật 14,0 / tấn công 12,7), nên đường tắt nằm ở **kiểu
cảnh**, không ở một con số đơn lẻ. Kiosk đứng trong đúng một căn phòng thường.

Hai ghi chú về chính bộ `phone_eval`: mỗi thư mục là **một clip** (kích thước file đồng
đều, tên tuần tự), nên 12 khung là một điều kiện chụp chứ không phải 12 mặt độc lập; và
khung là video dọc nhồi vào 1280×720 với **hai dải đen**, `fitted_box` kéo dải đen vào crop
— kiosk thật không có dải đen này (§3 đã ghi ở mục "tiền kiểm hình học").

### 22.4 Sửa

Augment **hoán nền** trong tập train: phần view wide ngoài vành 1,5× quanh mặt thay bằng
view wide của một mẫu khác trong luồng, rút bất kể nhãn, mép hoà Gauss 12% cạnh mặt, cổng
`p = 0,5`. Lý do từng ràng buộc ở KẾ HOẠCH §3 lớp 2. Nhánh đối chứng: run `20260911-1411`
(không hoán nền, cùng checkpoint gốc epoch 59, cùng lịch 60 → 90) — hai run khác đúng một
biến. Nghiệm thu bằng lệnh §20, cả BPCER lẫn APCER.

### 22.5 Nhánh 1,5× / p 0,5 không dịch chuyển cơ chế — đo giữa run, 15:45

Run `20260911-1438` (hoán nền `keep 1,5×`, `p 0,5`, nhãn cho mượn theo luồng) fine-tune từ
`best.pth` epoch 59, chấm `best.pth` của nó lúc epoch 68 — đang ở đỉnh LR của warm restart,
nên ACER tuyệt đối so với epoch 59 là so lệch pha; cột đáng đọc là bảng cắt bỏ view:

| Nhóm | full | t+t | w+w | | full epoch 59 | w+w epoch 59 |
|---|---|---|---|---|---|---|
| `live_vua` | 0,16 | 0,97 | **0,03** | | 0,20 | 0,01 |
| `live_rat_xa` | 0,41 | 0,71 | 0,23 | | 0,36 | 0,04 |
| `live_xa` | 0,32 | 0,82 | 0,11 | | 0,72 | 0,33 |
| `live_kho` | 0,85 | 0,94 | 0,51 | | 0,94 | 0,84 |

Nhánh wide vẫn phủ quyết `live_vua` y như trước; ACER @0,90 0,4079, `live_vua` 0/12 ở mọi
ngưỡng. Val trong lúc đó **tốt hơn** (EER 0,1407 so với 0,1602 của đối chứng cùng epoch) — val
là split cùng lệch cảnh, nên nó không đo được điều này.

Vì sao gần như không tác dụng — đo trên ba shard train (6.000 mẫu):

| | `wide_scale` p10 / p50 / p90 | keep 1,5×: diện tích hoán đổi p50 | keep 1,2× |
|---|---|---|---|
| thật | 1,41 / **2,02** / 2,70 | 45% | 65% |
| tấn công | 1,19 / **1,77** / 2,69 | **28%** | 54% |

`keep_scale` tính theo cạnh mặt, nhưng view wide chỉ đạt ~1,8–2,0× mặt ở trung vị, nên vành
1,5× phủ 73–84% cạnh view và phần hoán đổi là một dải mỏng bên ngoài. Nan cửa sát đầu người
trong `live_vua` nằm trong vùng giữ. Thêm vào đó, mẫu cho mượn rút theo tỉ lệ luồng (≈ 2 tấn công
: 1 thật) nên nền hoán vào vẫn nghiêng về cảnh phòng thường.

Nhánh kế: `keep 1,2×`, `p 0,7`, nhãn cho mượn rút 50/50 từ hai vòng riêng; cùng checkpoint
gốc, cùng lịch 60 → 90. Run `1438` dừng ở epoch 68; `1411` vẫn là đối chứng.

Ghi chú nhãn: trong code `LIVE = 0`, `SPOOF = 1`; hai bảng thống kê shard ở §22.3 và §22.5 đọc nhãn theo
hằng đó. Luồng train là ≈ 2 tấn công : 1 thật, và mẫu **thật** là bên có nhiều ngữ cảnh hơn.

---

## 23. Tổng liều augment của run một-backbone — tính từ config, 11/09

`config.resolved.yaml` của `20260911-1634_d3b227e_325fb6`: lật 0,5 · nén lại 0,5 · quang học
0,5 · cắt crop 0,15 · che 0,25 · nghiêng 0,35 · trượt 0,5. Không tính lật:

| | |
|---|---|
| P(mẫu tới model nguyên vẹn) | **0,052** |
| Kỳ vọng số phép trên một mẫu | **2,25** |
| P(0 / 1 / 2 / 3 / 4 / 5 / 6 phép) | 0,052 / 0,210 / 0,336 / 0,268 / 0,111 / 0,022 / 0,002 |
| P(≥ 3 phép) | **0,403** |

Từng phép có bảng riêng ở §9, §12, §13, §15; tổng liều thì chưa có arm nào đo. Luật ở KẾ HOẠCH
§3 lớp 2 ("Tổng liều augment phải đo").

---

## 24. Khung RGB565 thô từ chính board — nhiễu, thu nhỏ, lượng tử, điểm sống — đo 11/09

Lần đầu có ảnh **đúng đường ảnh của kiosk**: RGB565 thô từ `drv_camera`, không JPEG, không
qua điện thoại. Ca `[manual]` "metered frames reach the host as raw rgb565" của
`drv_camera/test_apps/sensor` (commit `c8e661b`) chạy vòng phơi sáng 40 khung cho hội tụ, rồi
cứ 6 khung đo sáng lại dump một khung hex qua USB console, kèm `level / exposure / gain16`
của chính khung đó. Host lưu PNG không mất bit (5/6/5 nhân bit lên 8 như `unpack_rgb565`) vào
`raw/device/ov5640/images/<phiên>_<seq>.png` và `meta/…json`.

| | |
|---|---|
| Khung lưu được | **73** (phiên a 12, b 5, c 2, d 54), một người, một phòng, người di chuyển góc và cự ly |
| Tốc độ | ~10 s một khung 307 KB, 60 khung ≈ 10 phút |
| Rớt | phiên d: 6/60 khung về thiếu byte hoặc lẫn dòng log watchdog |
| Phơi sáng | **868 dòng ở cả 73 khung** (trần 70,5 ms); gain16 54–64, median **64** (trần 4×); `level` 13–34, median 26 so với mục tiêu 30 |

Phòng này thiếu sáng với cảm biến: hai điều khiển kịch trần mà vẫn dưới mục tiêu, đúng bệnh
E7-T17. Mọi số dưới đây là ở **gain 4×**, tức trường hợp nhiễu nhất của camera.

### 24.1 Nhiễu cảm biến: dải augment nặng gấp 3–8 lần thực tế

Kênh lục (6 bit, bước lượng tử = 4 trên thang 8 bit), khối 16×16 phẳng nhất (20% khối có
phương sai thấp nhất sau khi trừ mặt phẳng), 72 khung:

| | |
|---|---|
| σ nhiễu trung vị mỗi khung | **3,03** (1,85–3,37) |
| Phụ thuộc mức sáng | **không đo được** — hệ số shot noise khớp ra ~0 ở 60/72 khung |
| σ sau khi trừ nhiễu lượng tử `4/√12 = 1,15` | ≈ **2,8** |

Dải train hiện tại `PHOTON_RANGE (60, 600)`, `READ_SIGMA_RANGE (0, 5)` sinh ở mức 128 một
σ shot từ `√(255·128/600) = 7,4` tới `√(255·128/60) = 23,3`. Camera thật ở gain tối đa
cho ≈ 3. Comment trong `data.py` gọi dải này là "đường OV5640" nhưng §3 và §9 không có phép đo
nhiễu nào; đây là phép đo đầu tiên và nó bác dải đó.

Model không nhìn pixel cảm biến mà nhìn crop 81 px do trung bình vùng, nên đo lại sau khi
thu nhỏ cả khung bằng `Image.BOX` theo đúng hệ số mặt/81 của bộ ảnh (mặt 86–197 px):

| Hệ số thu | tương ứng cạnh mặt | σ trung vị | p10–p90 |
|---|---|---|---|
| 1,0 | 81 px | 3,03 | 1,85–3,37 |
| 1,7 | 138 px (median) | **2,65** | 2,32–2,85 |
| 2,4 | 194 px | **2,44** | 2,16–2,66 |

Trung bình 2,9–5,8 pixel mà σ chỉ giảm 10–20%: phần lớn "nhiễu" này có tương quan không gian
(ISP của OV5640 đã lọc), không phải nhiễu trắng từng pixel. Đích cho augment là **σ 2,2–2,9,
gần như phẳng theo mức sáng**.

Chốt (đã duyệt 11/09, sửa plan §3 và `data.py`): `PHOTON_RANGE (8000, 16000)`,
`READ_SIGMA_RANGE (1,5; 3,0)`:

| photons / read | σ ở mức 30 | 128 | 230 |
|---|---|---|---|
| 16000 / 1,5 (nhẹ nhất) | 1,65 | 2,07 | 2,42 |
| 8000 / 3,0 (nặng nhất) | 3,16 | 3,62 | 4,04 |

Dải cũ ở cùng ba mức: 7,4–23,3 ở mức 128. Cổng `p=0,5` của nhóm quang học không đổi nên bộ ba
liều ở §23 giữ nguyên.

### 24.2 Thu nhỏ trung bình vùng (board) so với bilinear (train): không có khoảng cách

51 khung có mặt, cùng crop 1,0×, resize về 81 bằng `Image.BOX` (tương ứng `resample_square`
trên board) và `Image.BILINEAR` (đường train), chấm bằng model hai nhánh `1112`:

| | |
|---|---|
| Trung bình (BOX − BILINEAR) | **−0,003** |
| Lệch lớn nhất một khung | 0,049 (`a_001`: 0,834 so 0,883) |
| Sai khác pixel trung bình ở 81 px | 1,3–2,7 mức |

Không cần đổi cách resize ở bên nào.

### 24.3 Lượng tử 5/6/5: ảnh hưởng nhỏ và hai chiều

Áp lượng tử RGB565 (nhân bit lên như board) lên 111 khung `phone_eval` rồi chấm lại, cùng
model `1112`:

| Nhóm | n | as-is | 565 | Δ | qua @0,90 |
|---|---|---|---|---|---|
| attack_anh | 12 | 0,236 | 0,192 | −0,045 | 0 → 0 |
| attack_gan | 3 | 0,301 | 0,275 | −0,026 | 0 → 0 |
| attack_xa | 20 | 0,179 | 0,186 | +0,007 | 0 → 0 |
| live_gan | 12 | 0,993 | 0,995 | +0,002 | 12 → 12 |
| live_kho | 12 | 0,940 | 0,913 | −0,028 | 11 → **9** |
| live_rat_xa | 20 | 0,407 | 0,460 | +0,052 | 0 → 0 |
| live_vua | 12 | 0,227 | 0,267 | +0,039 | 0 → 0 |
| live_xa | 20 | 0,709 | 0,780 | +0,070 | 2 → **4** |

Không có chiều nhất quán và không nhóm nào đổi kết luận. Theo luật 1 của §3 lớp 2, chưa đủ
khoảng cách để thêm phép mô phỏng 565 vào train.

### 24.4 Điểm sống trên khung camera thật — một người, một phòng

Detector ở 160×120 tìm được mặt ở **51/73** khung (22 khung không có hộp: người ra mép khung,
quay nghiêng sâu, hoặc mờ chuyển động). Cạnh mặt 86–197 px trong khung 480×320, median
**138 px**, tức 29–66 px ở đầu vào detect, median 46.

Model `1112` (hai nhánh, mốc đang so), crop BOX, ngưỡng 0,90:

| Điểm sống | Khung |
|---|---|
| ≥ 0,90 | **39** (76%) |
| 0,50 – 0,90 | 4 |
| < 0,50 | **8** (16%): `b_002` 0,32 · `c_000` 0,03 · `d_005` 0,11 · `d_016` 0,04 · `d_019` 0,46 · `d_030` 0,02 · `d_033` 0,08 · `d_037` 0,06 |

BPCER@0,90 = **12/51 = 23,5%** trên cùng một người thật, cùng phòng, chỉ đổi chỗ đứng và góc.
Giữ đúng dải làm việc của KẾ HOẠCH §3 (0,25–0,42 m, tức cạnh mặt **113–191 px**): còn 46 khung,
12 khung rớt đều nằm trong dải, **BPCER@0,90 = 12/46 = 26,1%**; năm khung ngoài dải (86–111 px
và 197 px) đều được chấm ≥ 0,97. (Tiếp ở §25 với số nền trên hai bộ mới.)
`d_016` là bàn tay che mồm (bảng che ở KẾ HOẠCH §3 nói che mồm vô hại — trên camera thật
thì không). Các khung còn lại rớt khi người rời khỏi giữa khung: đúng cơ chế §22, nhánh wide
đọc căn phòng. Đây là bộ thước cho arm một-backbone sắp tới, và là bằng chứng trên miền
thiết bị rằng con số ACER trên `phone_eval` không phải chuyện riêng của điện thoại.

---

## 25. Số nền của `1112` trên LCC-FASD và SynthASpoof — đo 11/09

Hai bộ mới về (§1.2 KẾ HOẠCH), cắt bằng `xdomain_crop.py` theo hộp detector ở 160×120
(LCC evaluation: 7.555/7.580 có mặt; SynthASpoof: 2.000 ảnh mỗi kênh, đủ mặt). Chấm bằng
model hai nhánh `20260911-1112`, ngưỡng **0,996929** khớp trên `test:0:10` của CelebA-Spoof,
tức đúng cách firmware sẽ dùng một ngưỡng cố định:

| Bộ | n | live / attack | AUC | APCER | BPCER | HTER | EER |
|---|---|---|---|---|---|---|---|
| CelebA `test:10:` (nhà) | 39.072 | | 0,951 | 0,126 | 0,151 | 0,138 | 0,135 |
| **LCC-FASD evaluation** | 7.555 | 314 / 7.241 | **0,780** | 0,055 | **0,589** | 0,322 | 0,277 |
| SynthASpoof `bonafide` | 2.000 | 2.000 / 0 | | | **0,344** | | |
| SynthASpoof `printattack` | 2.000 | 0 / 2.000 | | 0,010 | | | |
| SynthASpoof `samsung_replayattack` | 2.000 | 0 / 2.000 | | 0,019 | | | |
| SynthASpoof `ipad_replayattack` | 2.000 | 0 / 2.000 | | **0,281** | | | |
| SynthASpoof `webcam_replayattack` | 2.000 | 0 / 2.000 | | 0,118 | | | |
| NUAA | 5.110 | 3.362 / 1.748 | 0,992 | 0,004 | **0,500** | 0,252 | 0,033 |

Cùng một hình ở cả ba bộ ngoài: ngưỡng khớp trên CelebA-Spoof **đuổi 34–59% người thật** đi
mà gần như không cho tấn công lọt. NUAA có EER 3,3% nên tách được, chỉ lệch ngưỡng; LCC-FASD
EER 27,7% là không tách được ở miền đó, đúng bộ có thật và giả cùng phòng chụp lại bằng điện
thoại. iPad là kênh phát lại khó nhất (APCER 28%), gấp 15 lần Samsung.

Đây là mốc để so arm một-backbone có LCC training và SynthASpoof train trong pool
(`train_split` 7 spec, hash config `271c09`). Với arm đó, LCC evaluation và SynthASpoof test
không còn hoàn toàn "khác miền": chúng là phần giữ lại của bộ đã train một phần, và bảng
phải ghi rõ như vậy.

---

## 26. Tỉ lệ lớp của pool ba bộ, và `live_weight` — tính 11/09

`SpoofTaskLoss` định nghĩa `live_weight` là **nghịch đảo tỉ lệ tấn công của pool**. Pool đổi
(KẾ HOẠCH §1.2) nên phải tính lại. Nguồn phải là **shard**, không phải danh sách id: §17.3 đã
chỉ ra ảnh detector không thấy mặt bị bỏ và điều đó lệch tỉ lệ.

| Phần của pool | Bản ghi | live | spoof | Nguồn tỉ lệ |
|---|---|---|---|---|
| CelebA-Spoof `train` | 417.816 | 145.227 | 272.589 | 1,877 đo ở §17.3 |
| LCC-FASD `training` ×5 | 41.410 | 6.102 | 35.308 | 1.223/7.076 của split, trừ 17 ảnh không thấy mặt |
| SynthASpoof `train` | 41.800 | 10.000 | 31.800 | 10.000 `BonaFide` + 31.800 `PAs`, detect 100% |
| **Cộng** | **501.026** | **161.329** | **339.697** | |

Tổng khớp đúng con số `train=501026` mà trainer in ra. Tỉ lệ spoof/live = **2,106**, nên
**`live_weight = 2,11`**.

Ba giá trị dễ nhầm, ghi rõ để không ai lấy nhầm:

| Giá trị | Nghĩa | Ở đâu |
|---|---|---|
| 1,97 | tỉ lệ **danh sách** của riêng CelebA-Spoof | `DU_LIEU` §3.2 |
| 1,877 | tỉ lệ **shard** của riêng CelebA-Spoof train | §17.3 |
| **2,11** | tỉ lệ **shard của cả pool** — cái hàm mất mát dùng | mục này |

Pool mới đẩy tỉ lệ tấn công lên vì hai bộ thêm vào đều lệch mạnh về phía tấn công: LCC-FASD
`training` chỉ **14,7%** ảnh thật, SynthASpoof `train` **23,9%**, so với 34,7% của CelebA-Spoof.
Tỉ trọng live của pool tụt từ 34,7% xuống **32,2%**.

---

## 27. Dọn đường dữ liệu cho model một backbone — đo 11/09

### 27.1 Val không còn thuần CelebA-Spoof

§25 đo được: ngưỡng khớp trên `test:0:10` của CelebA-Spoof **đuổi 34–59% mặt thật** ở ba miền
khác. Mà chính split ấy vừa chọn `best.pth` vừa là nơi `eval.py` khớp ngưỡng, tức cả hai quyết
định đều nhìn một miền.

`val_split` chuyển thành `["test:0:10", "lcc_development"]`:

| Phần | Bản ghi | Vai |
|---|---|---|
| CelebA-Spoof `test:0:10` | 20.000 | miền nhà, giữ nguyên để so được với các run trước |
| LCC-FASD `development` | 2.944 | miền điện thoại chụp lại trong phòng thường |
| **Cộng** | **22.944** | |

`development` **không** nằm trong pool train (chỉ `training` nằm), nhưng nó trùng 12 người với
`training` (`DU_LIEU` §4.2b) nên nó chỉ dùng để **khớp ngưỡng và chọn checkpoint**, không bao giờ
báo cáo như số khác miền. Hệ quả phải ghi rõ: **val EER của arm này không so được với val EER của
`1112`**; so sánh nằm ở bảng test và bảng khác miền.

### 27.2 Nhánh wide rời khỏi đường augment

Model một backbone không đọc view ngữ cảnh, nhưng phép cắt tỉ lệ crop **vẫn cắt view tight ra từ
nó**, nên không bỏ được lúc giải mã. Chỉ bỏ được sau bước đó: trượt, nghiêng, che, quang học và
nén lại giờ chỉ chạy trên view model thật sự ăn.

| | Một worker |
|---|---|
| Còn giữ view wide | 315 mẫu/s |
| Bỏ sau bước cắt tỉ lệ | **399 mẫu/s** |

**+27%** cho reader. Với 12 worker reader vốn đã trên mức 1.735 mẫu/s mà bước train tiêu thụ
(§13.2) nên epoch không ngắn lại, cái được là CPU và RAM — thứ đang hiếm trên máy này
(`memory: wsl-crash-build-parallelism`). `collate` trả tensor wide rỗng để mọi caller giữ nguyên
hình dạng bộ bốn.

Checkpoint hai view cũ vẫn chấm được: `load_run` đọc trọng số để suy ra `views` rồi **ghi ngược
vào cfg**, nên loader biết phải dọn hay giữ view thứ hai. Kiểm lại trên `1112`: `views -> both`,
batch ra đủ hai tensor 96×3×81×81.

---

## 28. 60 epoch có đủ không — đọc lại đường val của `1112`, 11/09

Câu hỏi: pool mới có cần nhiều epoch hơn 60 không. Đọc `tb` của run hai backbone `1112`,
sáu điểm val cuối (mỗi 2 epoch):

| | Đầu sáu điểm | Cuối |
|---|---|---|
| `train/lr` | 0,0001 | 0,0001 (cosine đã anneal hết) |
| `train/task` | 0,1002 | **0,1006** (phẳng, nhích lên) |
| `val/loss` | 1,0119 | **1,1306** (tăng đều) |
| `val/eer` | 0,1604 | 0,1526 |
| `val/auc` | 0,9277 | 0,9363 |
| ngưỡng khớp | 0,9898 | **0,9969** |

**60 epoch không cắt ngang việc học của run cũ — nó đã sang vùng overfit.** Loss train chạm
đáy và đi ngang, loss val tăng 0,12, chỉ EER và AUC còn bò tốt lên từng chút, và ngưỡng bị đẩy
sát 1 (đúng bệnh §12.4: không còn biên).

Dù vậy arm 11/09 đặt **90 epoch**, vì hai điều kiện đã khác:

- **Nửa số tham số**: 262.746 (một backbone) so với 525.490. Ít năng lực nhớ hơn thì điểm gối
  overfit tới muộn hơn.
- **Nhiều hơn 20,0% dữ liệu mỗi epoch** (501.026 so với 417.816) và trải trên ba bộ thay vì một.

Và giá của hai lựa chọn lệch hẳn nhau: đặt 90 mà nó overfit từ 60 thì `best.pth` vẫn giữ đúng
checkpoint tốt nhất, chỉ tốn thêm ~2,5 giờ GPU; đặt 60 mà nó còn đang lên thì mất cả run.

Cái phải theo dõi khi chấm: `best.pth` chọn theo **val EER**, mà bảng trên cho thấy EER vẫn
giảm trong lúc val loss tăng. Nên khi run xong phải chấm **cả `best.pth` lẫn `last.pth`** trên
miền thiết bị (§24.4) rồi mới chốt, chứ không tin một mình EER.

---

## 29. Chấm giữa chừng ở epoch 30 của arm một backbone — 11/09

Dừng trainer, chấm, resume (chạy song song là thứ đã giết một run lúc 15:42, xem
`memory: wsl-crash-build-parallelism`). Mỗi model dùng **ngưỡng do chính val của nó khớp**,
đúng cách firmware sẽ dùng: `1112` khớp ở 0,996929 trên val thuần CelebA, arm mới khớp ở
**0,811101** trên val CelebA + LCC development.

| Bộ | `1112` hai nhánh, 60 epoch, đã hội tụ | arm mới, epoch 30/90 |
|---|---|---|
| CelebA `test:10:` ACER | **0,1382** | 0,1506 |
| LCC evaluation AUC | 0,7797 | **0,8950** |
| LCC evaluation EER | 0,2771 | **0,1912** |
| LCC evaluation BPCER | 0,5892 | **0,4650** |
| SynthASpoof bona fide BPCER | 0,3435 | **0,1590** |
| SynthASpoof iPad APCER | **0,2805** | 0,4070 |
| NUAA AUC / EER | **0,9921 / 0,0327** | 0,9635 / 0,1000 |
| `phone_eval` EER / AUC | **0,1712 / 0,8917** | 0,2876 / 0,8229 |
| 73 khung board, qua ở ngưỡng riêng | ~24/47 | **~36–40/47** |

**Hình rõ và đáng lo: mọi bộ tiến bộ đều là bộ vừa đưa vào train** (LCC, SynthASpoof), còn hai
bộ thật sự chưa từng train — NUAA và `phone_eval` — đều **tệ đi**. Khung board tốt lên rõ rệt
nhưng bộ đó chỉ có mặt thật nên chỉ đo được một nửa.

Chưa kết luận được vì đây là epoch 30/90 đấu với một model đã hội tụ. Điều kiện để phán ở mốc
epoch 60: nếu NUAA và `phone_eval` vẫn kém `1112` thì hai bộ mới chỉ dạy model nhớ chính chúng,
và việc trộn vào train phải rút lại.

---

## 30. Chấm mốc hai, `best.pth` của epoch 57 — 12/09

Cùng cách §29: dừng trainer, chấm, resume; mỗi model dùng ngưỡng val của chính nó.

| Bộ | `1112` hai nhánh, thr 0,9969 | epoch 30, thr 0,8111 | **epoch 57, thr 0,8833** |
|---|---|---|---|
| CelebA `test:10:` ACER | 0,1382 | 0,1506 | **0,1208** |
| LCC evaluation AUC | 0,7797 | 0,8950 | **0,9126** |
| LCC evaluation HTER / EER | 0,3223 / 0,2771 | 0,2571 / 0,1912 | **0,2050 / 0,1877** |
| SynthASpoof bona fide BPCER | 0,3435 | 0,1590 | **0,1460** |
| SynthASpoof in / Samsung APCER | 0,0100 / 0,0190 | — | 0,0310 / 0,0385 |
| SynthASpoof iPad / webcam APCER | 0,2805 / 0,1180 | 0,4070 / — | 0,2900 / 0,1190 |
| NUAA HTER / EER | 0,2522 / **0,0327** | 0,2256 / 0,1000 | **0,2066** / 0,1292 |
| `phone_eval` EER / AUC | 0,1712 / 0,8917 | 0,2876 / 0,8229 | **0,1647 / 0,9150** |
| 73 khung board qua @0,90 | 35/47 | 35/47 | **44/47** |

**Điều kiện phán quyết đặt ở §29 đã có câu trả lời.** `phone_eval` — bộ chưa bao giờ vào train —
đi từ tệ hơn mốc cũ ở epoch 30 (EER 0,2876) tới **vượt mốc cũ** ở epoch 57 (0,1647 so với
0,1712), AUC 0,9150 so với 0,8917. Nên hai bộ dữ liệu mới không chỉ dạy model nhớ chính chúng.

Khung board: 44/47 mặt thật qua ở 0,90, so với 35/47. Ở ngưỡng vận hành riêng thì model mới
đuổi ~3 khung còn model cũ đuổi ~23.

**Chỗ còn kém là NUAA**: EER 0,1292 so với 0,0327, tức tách ảnh in kém hơn hẳn. Nhưng HTER ở
ngưỡng vận hành lại tốt hơn (0,2066 so với 0,2522). Đọc đúng: model cũ tách NUAA giỏi hơn mà
không có ngưỡng nào dùng được, model mới tách kém hơn nhưng dùng được.

Xuyên suốt bảng là **hiệu chỉnh**: ngưỡng 0,883 thay cho 0,997 sát trần của §12.4. APCER nhích
lên ở kênh in và Samsung chính là giá của ngưỡng thấp hơn, đổi lại BPCER giảm ở mọi miền.

---

## 31. Arm một backbone chạy hết 90 epoch — kết quả chốt, 12/09

Run `20260912-0107_fd87e15_5728fa` (nối tiếp `20260911-2001`), xong 03:39, 90 epoch, seed 42,
pool 501.026 bản ghi ba bộ, val 22.944 (CelebA `test:0:10` + LCC `development`).
`best.pth` là **epoch 79** (val EER 0,1121), `last.pth` là **epoch 89** (0,1160).
Mỗi model chấm ở ngưỡng val của chính nó.

| Bộ | `1112` hai nhánh | **best, epoch 79** | last, epoch 89 |
|---|---|---|---|
| Ngưỡng vận hành | 0,9969 | **0,9380** | 0,9302 |
| CelebA `test:10:` ACER | 0,1382 | **0,0968** | 0,1050 |
| LCC evaluation HTER / EER | 0,3223 / 0,2771 | 0,1737 / 0,1690 | **0,1754 / 0,1624** |
| SynthASpoof bona fide BPCER | 0,3435 | **0,1090** | 0,2315 |
| SynthASpoof in APCER | 0,0100 | 0,0110 | **0,0060** |
| SynthASpoof Samsung APCER | 0,0190 | 0,0345 | **0,0040** |
| SynthASpoof iPad APCER | 0,2805 | 0,2660 | **0,0695** |
| SynthASpoof webcam APCER | 0,1180 | 0,0435 | **0,0085** |
| NUAA HTER / EER | 0,2522 / **0,0327** | 0,2758 / 0,1315 | 0,2551 / 0,1374 |
| **`phone_eval` EER / AUC** | 0,1712 / 0,8917 | **0,0615 / 0,9838** | 0,1647 / 0,9320 |
| 73 khung board qua @0,90 | 35/47 | **43/47** | — |

**Kết quả chính: `phone_eval` EER giảm 2,8 lần, từ 0,1712 xuống 0,0615, AUC 0,8917 lên 0,9838.**
Đây là bộ chưa bao giờ nằm trong pool train của bất kỳ arm nào, nên nó là bằng chứng khái quát
hoá chứ không phải nhớ bài. Kiến trúc một backbone cộng hai bộ dữ liệu mới đã trả lời được câu
hỏi mở từ §22.

**Chọn `best.pth`** theo luật KẾ HOẠCH §4.2 (quyết định bằng miền thiết bị): `phone_eval` EER
0,0615 so với 0,1647 của `last.pth`. `last.pth` chặn tấn công SynthASpoof giỏi hơn hẳn (iPad
0,0695 so với 0,2660) nhưng thua rõ ở miền camera, và miền camera mới là thứ kiosk gặp.

**Hai điểm còn nợ:**

- **NUAA vẫn kém**: EER 0,1315 so với 0,0327 của model cũ. Ảnh in của NUAA là kiểu tấn công mà
  hai bộ mới không dạy, và nó là bộ khác miền duy nhất còn lại mà arm này thua.
- **Chính sách ngưỡng chưa chốt, và nó đang là nút thắt.** Ngưỡng khớp trên val ra 0,9380, trong
  khi `phone_eval` đạt EER ở 0,6204 và 73 khung board qua 43/47 ở 0,90 nhưng chỉ 21/47 ở 0,99.
  Model đã đủ tốt; cái sai bây giờ nằm ở chỗ lấy ngưỡng từ val của CelebA + LCC thay vì từ chính
  miền thiết bị. Đó là E8-T12.

---

## 32. CLE phá model một backbone sau INT8 — tìm nguyên nhân, 12/09

Export lần đầu theo đúng §3.7 cũ (Q1 = fold + CLE + bias) cho EER **0,1370** trong khi FP32
là 0,0895, tức **+53%**. Bảng tách ở `quant_ladder.md` §7 chỉ đích danh **CLE**: bỏ nó ra thì
INT8 còn tốt hơn FP32 (0,0860).

### 32.1 CLE không sai về hàm

Kiểm trực tiếp: fold BN rồi chạy `cle.apply`, so logit trước và sau trên cùng đầu vào.

| | |
|---|---|
| Số cặp CLE cân | 23 |
| Sai lệch logit lớn nhất | **0,0000** |

Phép cân là tương đương đúng như lý thuyết. Nên nguyên nhân không nằm ở tính đúng đắn.

### 32.2 Nó dời dải kích hoạt, mà TFLite lượng tử hoá kích hoạt theo per-tensor

Đo biên độ kích hoạt lớn nhất của từng conv trên 64 crop calib thật, trước và sau CLE:

| Lớp | Trước | Sau | Tỉ lệ |
|---|---|---|---|
| `down_4.expand.conv` | 6,09 | 19,04 | **3,12×** |
| `stage_2.blocks.0.expand.conv` | 6,50 | 17,14 | 2,64× |
| `stage_4.blocks.1.expand.conv` | 11,10 | 27,61 | 2,49× |
| … | | | |
| `stage_2.blocks.1.project.conv` | 9,38 | 2,67 | **0,28×** |
| `stage_4.blocks.0.project.conv` | 7,91 | 2,29 | 0,29× |
| `down_2.project.conv` | 13,03 | 3,83 | 0,29× |
| **Đỉnh toàn mạng** | **31,8** | **37,5** | |

CLE chỉ nhìn dải **trọng số**, còn TFLite lượng tử hoá **kích hoạt theo per-tensor**. Nó đẩy
các lớp `expand` lên tới 3,1× và kéo các lớp `project` xuống 0,28×. Nhánh `project` bị thu nhỏ
rồi cộng vào đường residual có biên độ nguyên vẹn, nên sau khi làm tròn INT8 phần lớn đóng góp
của nhánh ấy bị xoá. FP32 không hề hấn, INT8 thì mất.

### 32.3 Vì sao bản hai backbone không dính

Ba model hai backbone ở mục 2 của `quant_ladder.md` đều có CLE mà EER còn tốt hơn Q0. Giả
thuyết: gấp đôi số kênh cho mỗi giai đoạn nên biên độ trung bình mỗi kênh nhỏ hơn, và việc
ghép hai embedding trước lớp phân loại làm loãng sai số của một nhánh. **Chưa kiểm**, và
không cần kiểm để chốt, vì luật mới là đo từng nhánh chứ không bật mặc định.

### 32.4 Nợ để lại

`yunet_int8.tflite` và `mobilefacenet_int8.tflite` đang nằm trên board **đều được dựng khi CLE
còn bật mặc định**. Detect dùng `ReLU6` nên §3 lớp 1 nói CLE không chạy được trên nó, còn
**recognition dùng `ReLU` và giữ đủ 48/48 cặp**, nên nhánh ấy có thể đang chịu đúng lỗi này.
Phải chạy lại bảng tách cho recognition trước khi tin con số của nó (E6-T11).

---

## 33. Hạ ngưỡng vận hành từ 0,9380 xuống 0,75 — quét trên khung thật của board, 12/09

Run `20260912-0107_fd87e15_5728fa` chốt ngưỡng **0,9380** bằng val của chính nó (CelebA-Spoof
10 shard + LCC `development`). Ngưỡng ấy chưa bao giờ gặp ảnh của OV5640. Mục này quét lại nó
trên hai tập khung nguyên, một bên thật một bên giả, rồi chốt giá trị gieo cho NVS.

### 33.1 Hai tập và cách chấm

| Tập | Nguồn | Khung | Có mặt | Cỡ mặt |
|---|---|---|---|---|
| `live_button` | 8 ảnh JPEG board tự giữ khi bấm nút, phiên `toi1209` | 8 | 6 | 185–270 px |
| `live_dump` | 73 khung RGB565 dump qua console, phiên `s20260911a–d` | 73 | 51 | 86–197 px |
| `attack_*` | `interim/antispoof/phone_eval`, ảnh in và màn hình | 35 | 35 | 117–2026 px |

24 khung thật bị loại vì detector không tìm ra mặt: 2 tấm bấm nút là cảnh cửa sổ và hành lang
**không có mặt người trong khung** — detector đúng, không sinh mặt ma — và 22 khung dump cũ.

```bash
cd ml && .venv/bin/python -m facepipe.tasks.antispoof.eval \
  --run artifacts/antispoof/runs/20260912-0107_fd87e15_5728fa \
  --frames <thư mục live_*/attack_*> \
  --detector artifacts/detection/runs/20260831-1616_cc931df_36fbea/ckpt/best.pth \
  --thresholds 0.60 0.70 0.75 0.80 0.85 0.90 0.938
```

### 33.2 Bảng quét

BPCER đọc trên 57 khung thật của board, APCER trên 35 khung giả của `phone_eval`. Hai tập chấm
bằng hai lần chạy cùng lệnh trên, ghép tay — không có tập nào vừa thật vừa giả từ một camera.

| Ngưỡng | BPCER board | `live_button` | APCER | Ghi chú |
|---|---|---|---|---|
| 0,60 | 0,0000 | 6/6 | **0,0857** | 3 khung giả lọt |
| 0,70 | 0,0175 | 6/6 | 0,0000 | sàn an toàn |
| **0,75** | **0,0175** | **6/6** | **0,0000** | **chốt** |
| 0,80 | 0,0526 | 6/6 | 0,0000 | |
| 0,85 | 0,0877 | 6/6 | 0,0000 | |
| 0,90 | 0,1228 | 5/6 | 0,0000 | |
| 0,9380 | 0,2105 | 5/6 | 0,0000 | ngưỡng của run |

**Khung giả điểm cao nhất trong cả 35 tấm là 0,6851** (`attack_xa/013.jpg`, mặt 124 px), kế đó
0,6537 và 0,6173. Trên 0,70 là chặn sạch. Chọn 0,75 để có đệm 0,065 trên con mạnh nhất mà vẫn
chỉ trượt 1/57 khung thật.

Sáu tấm bấm nút, thứ gần cách dùng thật nhất: 0,9987 · 0,9938 · 0,9933 · 0,9852 · 0,9483 ·
0,8754. Tấm 0,8754 là tấm nghiêng mặt, sau lưng có màn hình sáng — nó trượt ở 0,9380 và qua ở
0,75.

### 33.3 Giới hạn của con số này

**35 mẫu giả là ít.** APCER 0,0000 trên 35 mẫu chỉ chặn trên được ở ~8,6% theo quy tắc ba. Đây
không phải bằng chứng chặn tuyệt đối.

**Khung giả chụp bằng camera điện thoại, không phải OV5640.** Ảnh in và màn hình đưa thẳng vào
OV5640 có thể ra phổ điểm khác. 0,75 là số dùng được ngay, không phải số chốt; E8-T12 chốt lại
khi có loạt `--spoof phone` / `--spoof print` thu bằng chính board.

**Ngưỡng chỉ đúng trong tầm mặt nó phục vụ.** Trên `phone_eval`, `live_rat_xa` (mặt 162 px) ở
0,75 chỉ qua 10/20, còn `live_gan`/`live_kho`/`live_vua` qua 12/12. Mặt càng nhỏ điểm càng tụt,
nên hạ ngưỡng không thay được việc đứng gần. Hạt giống `face_min_px` 113 px có thể quá rộng so
với dải này — chưa đo, để cho E8-T12.

### 33.4 Đã đổi

`CONFIG_VISION_SEED_LIVE_MIN_PERMILLE` 500 → **750**. Giá trị cũ nằm dưới cả mức 0,686 mà ảnh
giả đạt được, tức boot đầu là cho ảnh in lọt. Ngưỡng chạy thật vẫn ở NVS `vision/live_min`
(§4.9), `Kconfig` chỉ gieo lần boot đầu.

---

## 34. Ảnh thẻ đưa thẳng vào OV5640 vượt sàn — phép đo §33.3 còn nợ, 13/09

§33 chốt sàn 0,75 trên 35 khung giả **chụp bằng camera điện thoại**, và §33.3 ghi rõ giới hạn:
"Ảnh in và màn hình đưa thẳng vào OV5640 có thể ra phổ điểm khác". Mục này là phép đo đó.

### 34.1 Cách thu

Board chạy `drv_camera/test_apps/sensor`, ca `metered frames reach the host as raw rgb565`;
host kéo về bằng `ml/bench/device_client.py raw spoof1309 --spoof print --distance-cm 40`.
Vật thử: **một ảnh thẻ chính diện** giơ trước ống kính ở ~40 cm, lấp gần kín khung 480×320.
30 khung nguyên, 21 khung có mặt (9 khung detector không thấy mặt, rơi vào các bước đo sáng
tối/cháy), cỡ mặt **192–238 px** — nằm trên cả `face_min_px` 100 lẫn 113.

Chấm bằng chính run đang nạp trên board, `20260912-0107_fd87e15_5728fa`, checkpoint **float**
trên host, qua `facepipe.tasks.antispoof.eval --frames`.

### 34.2 Bảng quét

| Ngưỡng | Chặn được | **APCER** |
|---|---|---|
| 0,60 | 3/21 | 0,857 |
| **0,75 (đang gieo)** | **4/21** | **0,810** |
| 0,90 | 4/21 | 0,810 |
| 0,99 | 17/21 | 0,190 |

Trên board, cùng vật thử, `app_tasks` in ra bốn phán quyết `MATCH` với liveness **0,767 ·
0,979 · 0,990 · 0,998** — ba trong bốn nằm trên 0,97.

**Không có điểm vận hành nào dùng được.** 0,90 không chặn thêm khung nào so với 0,75; 0,99 chặn
được 81% nhưng §9 đã đo một **mặt thật** trên board chấm 0,9936 (trượt ngưỡng 0,997355) và
§12.4 đo BPCER 12–18% ở vùng ngưỡng đó trên 6.000 bản ghi. Nâng sàn là đổi ảnh giả lọt lấy
người thật bị từ chối, không phải sửa lỗi.

### 34.3 Không phải lỗi firmware, không phải lỗi INT8

Board chấm bằng INT8 + tiền xử lý C++ (`ai_engine/src/antispoof/preproc.cpp`), host chấm bằng
float + tiền xử lý Python, hai đường độc lập, **cùng một phổ điểm** trên cùng vật thử. Crop của
firmware cũng đúng: `config.resolved.yaml` của run ghi `views: tight`, và `preproc.cpp` cắt
đúng 1,0× hộp mặt. Lỗi không nằm ở tầng thiết bị.

### 34.4 Nguyên nhân: lớp tấn công của bộ train không chứa thứ này, và crop 1,0× cắt mất bằng chứng

Trên CelebA-Spoof, chính model này cho **trung vị lớp tấn công 0,0008** so với lớp thật 1,0000
(§12.4) — nó phân biệt tốt trong miền nó được train. Cách biệt giữa 0,0008 và 0,98 là **khoảng
cách miền**, không phải model kém.

Hai thứ giải thích khoảng cách ấy, và cả hai đều kiểm được:

1. **Crop 1,0× không chứa bằng chứng.** Khung thu được cho thấy ảnh thẻ lấp kín khung: mép giấy,
   viền vật mang ảnh và vệt loang trên nền đều nằm **ngoài** ô vuông 1,0× quanh hộp mặt. Model
   chỉ được nhìn đúng phần mặt, mà phần mặt của một ảnh thẻ chính diện thì không khác mặt thật.
   `CROP_SCALES` của `celeba_spoof_parquet.py` sinh **hai view**: `tight` 1,0 và `wide` 2,7, và
   mỗi bản ghi trong shard đều có đủ `*.tight.jpg` lẫn `*.wide.jpg` — nhưng **cả 12 run của
   nhánh này đều `views: tight`**, chưa run nào train `wide`. MiniFASNet gốc dùng 2,7 và 4,0
   đúng vì lý do trên.
2. **Đường tắt tư thế.** §9 quan sát trên board: mặt chính diện ra LIVE, mặt quay nghiêng ra
   SPOOF, và đặt giả thuyết model học tương quan tư thế thay vì độ nổi. Ảnh thẻ là khuôn mặt
   chính diện, đủ sáng, sạch nhất có thể — nó rơi đúng vào đầu "live" của đường tắt ấy.

### 34.5 Việc phải làm

- **Train arm `wide` 2,7** rồi so với arm `tight` trên cùng seed, cùng `split.lock`, cùng số
  epoch (§4.2 của CLAUDE.md), chấm cả trên CelebA-Spoof lẫn 21 khung của mục này. Dữ liệu đã
  nằm sẵn trong shard, chỉ thiếu lần train.
- **Thu tập tấn công miền thiết bị cho đủ**: 21 khung một vật thử không phải một tập. Cần nhiều
  ảnh, nhiều cự ly, in và màn hình, và một tập live cùng cảm biến để đọc BPCER.
- **Cho tới lúc đó, nhánh chống giả của kiosk không chặn được ảnh in chính diện.** Ghi đúng như
  vậy vào báo cáo, không ghi là đã có chống giả.

---

## 35. Sáu checkpoint trên cùng 21 khung giả và 7 khung thật của board — 13/09

§34 kết luận crop `tight` 1,0× cắt mất bằng chứng. Mục này chấm **mọi checkpoint còn `best.pth`
của nhánh** trên cùng bộ khung của §34, cộng 7 khung mặt thật thu cùng buổi cùng cảm biến
(`live1309`, cỡ mặt 147–180 px). Cùng detector, cùng đường code, cùng lệnh.

### 35.1 Bảng

`views` đọc từ chính state dict: có khoá `wide.*` là hai nhánh.

| Run | views | tham số | epoch | giả chặn @0,50 | thật qua @0,50 | ACER@0,50 | AUC |
|---|---|---|---|---|---|---|---|
| `20260910-0947_a51978c` | both | 0,540M | 6 | 19/21 | 5/7 | 0,190 | 0,9116 |
| **`20260910-1043_2b33c30`** | **both** | 0,540M | 30 | **19/21** | **7/7** | **0,048** | 0,9048 |
| `20260910-1538_09a1263` | both | 0,540M | 36 | 19/21 | 7/7 | 0,048 | 0,9048 |
| `20260911-1112_a3fd8e1` | both | 0,540M | 60 | 17/21 | 7/7 | 0,095 | **0,9184** |
| `20260911-1438_6519ac4` | both | 0,540M | 68 | 16/21 | 7/7 | 0,119 | 0,8844 |
| `20260912-0107_fd87e15` **(đang nạp)** | **tight** | 0,270M | 80 | **2/21** | 7/7 | **0,452** | 0,8707 |

`1043` giữ nguyên 19/21 chặn và 7/7 qua ở **cả 0,50 lẫn 0,75**, tức dải ngưỡng dùng được rộng
chứ không phải một điểm may. Sàn 0,75 của §33 đang gieo nằm gọn trong dải đó.

### 35.2 Điều bảng này nói

**Model một nhánh `tight` duy nhất của cả nhánh chính là model đã đem đi deploy**, và nó là
model duy nhất không chặn được ảnh thẻ. Năm checkpoint hai nhánh, trải từ epoch 6 tới 68, qua
ba cấu hình train khác nhau, đều chặn 16–19 trên 21. Đây không còn là một phép so hai model mà
là tương quan trên sáu điểm: **bằng chứng nằm ở view `wide` 2,7**, đúng như §34.4 khoanh.

Thứ hai, **train dài hơn làm tệ đi trên miền thiết bị**: trong họ hai nhánh, epoch 30 chặn
19/21 còn epoch 68 chặn 16/21. §29–§31 chốt arm một backbone bằng CelebA-Spoof, LCC và
SynthASpoof; trên miền thiết bị thứ tự đảo lại.

### 35.3 Giới hạn

**7 khung thật là quá ít để đọc BPCER.** BPCER 0,000 ở đây chặn trên được ~35% theo quy tắc ba,
nên nó **không** chứng minh model không từ chối oan — §24.4 đã đo `1112` cho BPCER@0,90 = 23,5%
trên 51 khung thật. Bảng này chỉ kết luận chắc được **phía tấn công**: 2/21 so với 19/21 không
phải nhiễu mẫu. Chốt ngưỡng vận hành vẫn phải có tập live đủ lớn trên cùng cảm biến.

Cả 21 khung giả đến từ **một vật thử** (một ảnh thẻ, một cự ly). Một tập tấn công thật cần
nhiều ảnh, cả in lẫn màn hình, nhiều cự ly và nhiều mức sáng.

---

## 36. Sáu checkpoint trên 64 khung thật của board — đóng lỗ hổng mẫu của §35, 13/09

§35.3 nói thẳng 7 khung thật không đọc được BPCER. Mục này gộp **mọi khung thật đang có trên
đĩa**: `toi1209` (nút giữ khung), `s20260911a–d` (dump console) và `live1309` (thu 13/09) —
95 khung, **64 khung có mặt**, cỡ mặt **86–270 px**. Lớp tấn công giữ nguyên 21 khung ảnh thẻ
của §34. Cùng detector, cùng lệnh, checkpoint float.

| Run | views | epoch | **AUC** | EER | ACER thấp nhất |
|---|---|---|---|---|---|
| `20260912-0107_fd87e15` **(đang nạp)** | tight | 80 | **0,6510** | 0,4252 @0,980 | 0,413 @0,75 |
| `20260910-0947_a51978c` | both | 6 | 0,9397 | 0,0945 @0,143 | 0,180 @0,40 |
| `20260910-1043_2b33c30` | both | 30 | 0,9263 | 0,0945 @0,427 | 0,102 @0,50 |
| **`20260910-1538_09a1263`** | **both** | **36** | **0,9449** | **0,0945 @0,550** | **0,0789 @0,40** |
| `20260911-1112_a3fd8e1` | both | 60 | 0,8624 | 0,1496 @0,817 | 0,150 @0,75 |
| `20260911-1438_6519ac4` | both | 68 | 0,8497 | 0,1812 @0,699 | 0,157 @0,75 |

### 36.1 Ba điều bảng này chốt

**Model đang nạp gần như không phân biệt được trên miền thiết bị**: AUC 0,6510, và 0,5 là đoán
mò. Mọi ngưỡng đều cho ACER ≥ 0,41. Đây không phải chuyện lệch ngưỡng, là chuyện model.

**`1538` ở sàn 0,40 chặn 19/21 khung giả và cho qua 60/64 khung thật** — ACER 0,0789, tốt hơn
bản đang nạp **5,2 lần**, AUC 0,651 → 0,945. Sàn vận hành của nó nằm quanh **0,40–0,55**, không
phải 0,75 của §33: ngưỡng phải gieo lại theo model, không mang từ model này sang model kia.

**Train dài hơn làm tệ đi trên miền thiết bị.** Trong họ hai nhánh: epoch 36 cho AUC 0,945,
epoch 60 còn 0,862, epoch 68 còn 0,850, và bản một nhánh 80 epoch chạm 0,651. §29–§31 chốt arm
bằng CelebA-Spoof, LCC và SynthASpoof; trên khung của chính cảm biến này thứ tự đảo ngược. Đây
là lý do §4.2 của `CLAUDE.md` bắt so bằng **accuracy sau INT8 trên `test_device`**.

### 36.2 Còn lại

21 khung giả vẫn đến từ **một ảnh thẻ, một cự ly, một mức sáng**: APCER 0,0952 nghĩa là đúng
2 khung lọt, nên con số ấy còn rộng. 64 khung thật đến từ **một người**. Điểm ở đây là **float**;
sau INT8 phổ điểm sẽ dịch, nên ngưỡng chỉ chốt được sau khi export và chấm lại trên board.

---

## 37. Bốn đường đã thử và loại, cho cùng một đòn tấn công — 13/09

§34 và §36 chốt rằng ảnh chân dung chụp lại qua OV5640 lọt qua nhánh chống giả. Mục này ghi
bốn đường đã thử để bịt, và vì sao từng đường **không dùng được** — để lần sau không ai mất
công đi lại.

### 37.1 Nâng ngưỡng — loại

Không có điểm vận hành nào: 0,90 không chặn thêm khung nào so với 0,75, còn 0,99 thì §9 đã đo
một mặt **thật** trên board chấm 0,9936 và §12.4 đo BPCER 12–18% quanh vùng đó (§34.2).

### 37.2 Quay lại model hai backbone — loại

Trên miền thiết bị nó thắng rõ (§36: AUC 0,9449 so với 0,6510). Nhưng chấm nó lên **chính 111
khung của §22**:

| | `1538` hai nhánh | `0107` một nhánh (đang nạp) |
|---|---|---|
| `live_rat_xa` qua @0,50 | **0/20** | 20/20 |
| `live_vua` qua @0,50 | **0/12** | 12/12 |
| `live_xa` qua @0,50 | 1/20 | 19/20 |
| BPCER @0,50 | **0,671** | 0,013 |
| AUC | 0,629 | **0,984** |

Nó **từ chối 2/3 người thật**, đúng cơ chế §22 đã chứng minh nhân quả: nhánh wide phán theo nền.
Ảnh thẻ nền trắng phẳng mép sắc bị chặn là **trúng do tình cờ**, cùng cơ chế bắn nhầm vào người
thật đứng trước cửa gỗ. Đổi một lỗ hổng lấy một lỗ hổng lớn hơn.

### 37.3 Cổng trên cho cỡ mặt — loại

21/21 khung tấn công nằm ở 193–239 px, trên trần 191 px của dải §3, còn 7 khung mặt thật cùng
buổi nằm ở 147–180 px. Nhưng tiền đề "bản sao thì nhỏ về vật lý nên phải dí sát" **sai**: thử
lại bằng ảnh mở trên màn PC, mặt rơi đúng giữa dải hợp lệ và vẫn được chấm. Kẻ tấn công chọn cả
cự ly lẫn cỡ bản sao, nên cổng hình học chỉ đuổi nó sang một cự ly khác.

### 37.4 Thêm NUAA vào tập train — loại vì đã giải xong

Model hiện tại chấm NUAA (ảnh in, webcam 2010) ở **AUC 0,9992, APCER 0,0006**, và AxonData cho
replay mobile 0,0125 / replay display 0,0667. **Tấn công phẳng trên camera khác đều bị chặn.**
Vấn đề không phải lớp tấn công chưa được học.

### 37.5 Làm sắc ảnh trước khi vào model — loại, và nó đi ngược

Nhìn bằng mắt thì khác biệt rất rõ: phóng to vùng trán, khung tấn công **phẳng như sáp**, không
sợi tóc không vi cấu trúc; khung mặt thật có cả hai. Nhưng quét unsharp mask r2 trên cả bộ:

| Mức | Ảnh giả chặn @0,50 | APCER | AUC |
|---|---|---|---|
| không | 2/21 | 0,905 | 0,651 |
| +100% | 1/21 | 0,952 | 0,631 |
| +200% | 1/21 | 0,952 | 0,592 |
| +350% | **0/21** | **1,000** | **0,545** |

Đơn điệu và ngược chiều: thêm tần số cao thì model càng đọc ra "thật".

### 37.6 Điều bốn phép thử này gộp lại chỉ ra

Đầu vào của nhánh là **81×81**. Mặt tấn công 195 px và mặt thật 150 px đều bị thu về ngần ấy,
nên **mọi vi cấu trúc mà mắt dùng để phân biệt đã bị xoá trước khi model nhìn thấy**. Cái còn
lại ở 81×81 là dấu hiệu thô — màu, ánh sáng, bố cục, kiểu cảnh — và ở mức thô ấy một chân dung
studio chụp lại **không khác** một khuôn mặt thật. §22.3 đã đo đúng cơ chế đó từ phía dữ liệu:
lớp thật của CelebA-Spoof là ảnh sự kiện người nổi tiếng, lớp giả là người cầm ảnh trong phòng
thường, nên model học **kiểu cảnh** chứ không học độ sống.

Hai đường còn lại, cả hai đều tốn một lần train và chưa thử:

1. **Nâng độ phân giải đầu vào** khỏi 81×81 để vi cấu trúc sống sót. Đổi kiến trúc, đổi arena,
   và §8 của `latency.md` cho thấy nhánh này đã tốn 234 ms — nâng cạnh lên 128 là nhân ~2,5 lần
   số phép tính.
2. **Tìm một dấu hiệu sống sót qua phép thu về 81×81** — §38 làm việc đó và tìm ra một cái.

---

## 38. Dấu hiệu nào sống sót qua phép thu về 81×81 — quét đặc trưng trên ba miền, 13/09

§37.6 đặt câu hỏi: ở 81×81 thì còn dấu hiệu nào. Mục này quét bảy đặc trưng tính trên crop mặt
chuẩn hoá về 128 px, chấm AUC **trên ba miền độc lập** — nếu một đặc trưng đổi dấu giữa hai
miền thì nó là đặc tính của chuỗi thu ảnh, không phải của sự sống.

### 38.1 Bảng quét

AUC đọc với **lớp thật là dương**: trên 0,5 nghĩa là mặt thật có giá trị cao hơn.

| Đặc trưng | CelebA-Spoof val (4.000) | `phone_eval` (111) | OV5640 (85) |
|---|---|---|---|
| **`sat_mean`** độ bão hoà trung bình | **0,8548** | **1,0000** | **0,9829** |
| **`chroma_hp`** tần số cao của sắc độ | 0,7113 | 0,9143 | 0,9062 |
| `hp_energy` năng lượng tần số cao | — | 0,1045 | 0,8624 |
| `luma_std` | — | 0,1545 | 0,7589 |
| `hp_spread` | — | 0,8320 | 0,0037 |
| `spec_frac` | — | 0,2199 | 0,1272 |
| `luma_mean` | 0,4169 | — | — |

**Mọi đặc trưng kết cấu đều đổi dấu giữa hai miền.** `hp_energy` cho 0,86 trên OV5640 và 0,10
trên `phone_eval`: màn hình chụp lại bằng camera điện thoại sinh **moiré** nên tấn công *nhiều*
tần số cao hơn mặt thật, còn qua OV5640 thì ống kính mềm xoá moiré và bản sao nhoè đi nên tấn
công *ít* hơn. Dùng kết cấu là học đặc tính của một chuỗi ống kính, và đó đúng là cái bẫy §22.3
đã chỉ ra ở trục khác.

**Chỉ hai đặc trưng màu giữ nguyên dấu trên cả ba miền**, kể cả trên chính phân bố train. Cả
hai là thống kê **tần số thấp** nên chúng **sống sót qua phép thu về 81×81** — đúng thứ §37.6
nói là đã mất. Lý do vật lý: bản sao đi qua **hai lần đường màu** (màn hình hoặc mực in, rồi
cảm biến), mỗi lần bóp dải màu, nên da mất bão hoà.

### 38.2 Vì sao model không dùng nó

Model nhận RGB nên nó **có** thông tin ấy. Nhưng chuỗi augment bóp nó: `photometric` đổi
`contrast` trong 0,50–1,50 và `white_balance` từng kênh trong 0,86–1,16, mỗi phép `p = 0,5`.
Đo trên 2.000 bản ghi val, cùng ảnh, trước và sau augment:

| | AUC của `sat_mean` | trung vị lớp thật | trung vị lớp giả |
|---|---|---|---|
| Ảnh gốc trong shard | **0,8609** | 0,4083 | 0,2531 |
| Sau `photometric` | **0,7185** | 0,3124 | 0,2170 |

Augment **không xoá hẳn nhưng làm yếu đi rõ**, và model chọn đường tắt kiểu cảnh thay vì dấu
hiệu bị làm nhiễu này.

### 38.3 Vì sao **không** chốt nó thành một cổng cứng

| Bộ | Ảnh giả | Mặt thật |
|---|---|---|
| OV5640 | min 0,131 · med 0,369 · **max 0,413** | **min 0,282** · p5 0,356 · med 0,707 |
| `phone_eval` | min 0,069 · med 0,072 · **max 0,238** | **min 0,244** · med 0,299 |

Trên `phone_eval` hai lớp **tách hẳn**. Trên OV5640 chúng chồng ở 0,282–0,413, và một cổng đặt
ở 0,42 chặn được 21/21 khung tấn công nhưng **biên chỉ 1,7%** so với khung giả đậm màu nhất,
đổi lấy ~10% mặt thật bị từ chối. Mức tuyệt đối còn phụ thuộc màn hình và giấy in: một ảnh rực
rỡ trên màn OLED tốt sẽ vượt. **Cổng ấy chặn đúng tấm ảnh này chứ không chặn được loại tấn công
này**, nên nó không được nạp.

### 38.4 Cái dùng được

Dấu hiệu đúng, nhưng phải để **model** cân nó cùng mọi thứ khác thay vì một ngưỡng cứng, và
phải để nó **học được** — tức thu hẹp phần augment đang bóp chính nó. Hai thay đổi, cùng giữ
nguyên 81×81 và không thêm một phép tính nào lúc suy luận:

1. **Thu hẹp `EXPOSURE_CONTRAST_RANGE` và `WHITE_BALANCE_RANGE`** về quanh mức mà OV5640 thật
   sự tạo ra, thay vì dải rộng đang dạy model bỏ qua màu.
2. **Thêm một kênh sắc độ** vào đầu vào để dấu hiệu không phải tự mò ra từ RGB: stem conv nhận
   4 kênh thay vì 3, chi phí thêm đúng một hàng trọng số ở lớp đầu.

Cả hai cần một lần train và **không cần một khung dữ liệu mới nào**.

---

## 39. Thu hẹp augment màu — giả thuyết §38.4 bị bác, 13/09

§38.2 đo được `photometric` kéo AUC của `sat_mean` từ 0,8609 xuống 0,7185 và §38.4 suy ra:
nới lỏng phần bóp màu thì model dùng được dấu hiệu ấy. Mục này chạy thử và **bác nó**.

### 39.1 Cách chạy

Run `20260913-2224_bb2e219_cb1f01`, khởi động ấm từ `best.pth` của chính model đang nạp
(`20260912-0107`), 10 epoch, LR 0,002, warmup 1, **đúng một biến đổi**:

| | Bản đối chứng | Run này |
|---|---|---|
| `exposure_contrast_range` | 0,50 – 1,50 | **0,90 – 1,10** |
| `white_balance_range` | 0,86 – 1,16 | **0,97 – 1,03** |

Cùng seed 42, cùng `split.lock`, cùng pool 501.026 bản ghi, cùng kiến trúc 81×81 một backbone.
Hai dải ấy thành tham số dataset trong cùng lần sửa, nên `config.resolved.yaml` của run tự khai.

### 39.2 Kết quả — tệ hơn ở cả ba miền

| | val EER | Thiết bị AUC | `phone_eval` AUC |
|---|---|---|---|
| `20260912-0107` đang nạp | **0,1121** | **0,6510** | **0,9838** |
| `20260913-2224` thu hẹp màu | 0,1994 | 0,5766 | 0,5353 |

`phone_eval` sập nặng nhất: `live_rat_xa` 0/20, `live_vua` 0/12, `live_xa` 0/20 khung mặt thật
qua được ở mọi ngưỡng dưới 0,90 — cùng kiểu hỏng mà §37.2 đo trên model hai nhánh.

**Dải rộng ấy không chôn dấu hiệu màu, nó đang mua sự bền vững.** Cắt nó đi thì model bám sát
phân bố màu của tập train và gãy ngay khi gặp một chuỗi camera khác. Giả thuyết §38.4 điểm 1
**đóng lại**.

### 39.3 Điều phép đo này chưa kết luận được

Run dài **10 epoch từ một khởi động ấm**, bản đối chứng dài **90 epoch**: một phần sa sút có
thể chỉ là chưa hội tụ lại chứ không phải do dải augment. Val EER đi 0,2830 → 0,1994 rồi phẳng
(mức cải thiện epoch cuối còn 0,004), nên nó đã gần đáy của lịch này, nhưng **muốn kết tội dứt
điểm phải chạy đủ 90 epoch** — đó là phép so mà §4.2 của `CLAUDE.md` đòi.

Điểm 2 của §38.4 — **kênh sắc độ tường minh** — chưa bị động tới: nó không nới lỏng augment mà
đưa thẳng đại lượng vào đầu vào, nên kết quả ở đây không nói gì về nó.

## 40. Vì sao ảnh thẻ trên màn hình vượt sàn — truy tới thành phần pool train, 14/09

Bốn giả thuyết bị bác trong ngày, và nguyên nhân thật nằm ở chỗ không ai nhìn: tỉ trọng từng
kênh tấn công trong `train_split`.

### 40.1 Bộ khung board có nhãn: sửa lại còn 21 giả và 13 thật

`raw/device/ov5640` có 125 ảnh và 125 json, nhưng **chỉ 52 json mang khoá `is_spoof`**. Bảy
mươi ba khung `s20260911*` là ảnh dump lúc chỉnh cảm biến 11/09 và **không có nhãn nào**;
§36 đã coi chúng là mặt thật, nên con số "64 khung thật" của mục đó không đứng được.

Trong phần có nhãn còn hai chỗ sai, đọc ra bằng cách mở ảnh lên xem:

| Khung | Nhãn trong json | Thực tế |
|---|---|---|
| `spoof1309_000`–`006` | giả | **mặt thật**, đầu lọt nửa dưới khung |
| `spoof1309_017`, `018` | giả | khung hỏng, không có mặt |
| `spoof1309_007`–`016`, `019`–`029` | giả | đúng: ảnh thẻ trên màn hình điện thoại |

Detector không bắt được mặt trong đúng 9 khung sai ấy, nên chúng chưa bao giờ lọt vào một
phép đo nào — nhưng đó là may, không phải thiết kế. `raw/` là read-only (CLAUDE.md §4.2) nên
json giữ nguyên; bảng này là nơi ghi nhãn đúng.

**Bộ phán quyết từ đây: 21 khung giả và 13 khung thật** (`live1309` 7, `toi1209` 6). Nhỏ, nên
mọi tỉ lệ dưới đây có bước nhảy 1/21 ≈ 0,048.

`live1309` chụp 20:26, `spoof1309` chụp 20:19–20:22 — cách nhau 4 phút, cùng người, cùng
phòng, cùng 40 cm. Đây là cặp đối chứng sạch nhất đang có.

### 40.2 Board đang chạy model 3 kênh, không phải bản chroma

Chấm trên 21 + 13 khung ở §40.1, crop dựng đúng như `preproc.cpp`:

| File | Kênh | sha256 | Thật (med) | Giả (med) | AUC | @0,75 BPCER/APCER |
|---|---|---|---|---|---|---|
| `minifasnet_int8.tflite` — **đang nạp** | 3 | `57f1f4f5…` | 0,998 | **0,984** | 0,6960 | 0,000 / **0,857** |
| `spoof_chroma_int8.tflite` | 4 | `047b4b46…` | 0,997 | 0,733 | 0,8755 | 0,000 / **0,476** |

Kênh sắc độ giảm tỉ lệ lọt gần một nửa, nhưng **chưa bao giờ được nạp lên board**: ba file
firmware đọc được 4 kênh còn chưa commit. Mọi quan sát trên phần cứng tới hôm nay đều là của
bản 3 kênh.

### 40.3 Lệch tiền xử lý giữa train và board không đáng kể

Shard cắt bằng `crop_views`: crop → 128 px → JPEG q95 → 81 px. Board: crop → trung bình ô
thẳng xuống 81 px, không có JPEG bao giờ. Chấm cùng model chroma qua ba đường:

| Đường crop | Khung board AUC | `unique_pair` AUC |
|---|---|---|
| shard (JPEG 95) | 0,8718 | 0,7914 |
| bỏ JPEG | 0,8755 | 0,7904 |
| đúng như board (area, thẳng 81) | 0,8755 | 0,8000 |

Chênh dưới 0,03. **Lệch có thật trong code nhưng không phải nguyên nhân**, và số đo trên PC
đại diện đúng cho board.

### 40.4 Quang học của board không phá dấu hiệu

Ép crop qua đúng nút thắt của board — làm mềm theo tỉ lệ thu nhỏ, hạ về mặt 160 px, lượng tử
RGB565 — rồi chấm lại bằng model chroma, 300 ảnh mỗi lớp:

| Nguồn | AUC gốc | AUC sau khi ép |
|---|---|---|
| LCC-FASD `training` | 1,0000 | 1,0000 |
| SynthASpoof webcam replay | 0,9805 | 0,9851 |
| SynthASpoof Samsung replay | 0,9759 | 0,9781 |
| SynthASpoof print | 0,9732 | 0,9728 |
| SynthASpoof **iPad replay** | **0,8729** | **0,8872** |

Không nguồn nào sụt. Giả thuyết "độ phân giải của OV5640 xoá mất vết chụp lại" **bị bác**.

### 40.5 Độ khó xếp theo loại tấn công, không theo miền

Trung vị điểm sống của phía tấn công, cùng model chroma:

| Tấn công | Trung vị | Bắt được ở 0,75? |
|---|---|---|
| LCC-FASD | 0,001 | có |
| SynthASpoof webcam replay | 0,069 | có |
| `unique_replay` (phát lại, quay bằng điện thoại) | 0,151 | có |
| SynthASpoof print | 0,170 | có |
| SynthASpoof Samsung replay | 0,240 | có |
| **SynthASpoof iPad replay** | **0,809** | **không** |
| **Ảnh thẻ trên điện thoại, khung board** | **0,733** | **không** |

Mọi tấn công để lại vết nhìn thấy được — vân sọc, vân giấy, hạt nén — đều bị bắt. Hai ca thua
là đúng hai ca **màn hình tốt, phơi sáng chuẩn, không để lại vết**, và đòn tấn công thật của
board rơi vào đó.

Mặt thật cho trung vị **≈ 0,997 ở mọi tập**. Model quá tự tin: iPad replay có AUC 0,8729, tức
là vẫn còn tín hiệu, nhưng trung vị tấn công 0,809 nằm sát 0,997 nên **không còn khoảng đặt
ngưỡng**. Đó là lý do mọi lần chỉnh ngưỡng đều thất bại.

### 40.6 Pool train đặt ngược với độ khó

Đếm bản ghi thật trong shard, `train_split = [train, lcc_training ×5, synth_training]`:

| Nguồn | Bản ghi | % pool | AUC của model |
|---|---|---|---|
| CelebA-Spoof `train` | 417.816 | **83,4 %** | nhãn lẫn phong cách ảnh (§22.3) |
| LCC-FASD `training` ×5 | 41.410 | 8,3 % | **1,0000** — đã giải xong |
| SynthASpoof `train` | 41.800 | 8,3 % | |
| ├ BonaFide | 10.000 | 2,0 % | |
| ├ Samsung replay | 10.000 | 2,0 % | 0,9759 |
| ├ webcam replay | 10.000 | 2,0 % | 0,9805 |
| ├ print | 1.800 | 0,4 % | 0,9732 |
| └ **iPad replay** | **10.000** | **2,0 %** | **0,8729** |

**Kênh tấn công duy nhất mà model chưa giải được chiếm 2,0 % pool**, trong khi bộ đã đạt AUC
1,0000 được nhân 5 lần và bộ có nhãn lẫn phong cách ảnh chiếm 83,4 %. Model đang tiêu gần hết
sức vào những ca đã thắng từ lâu.

`synth_training` gộp cả bốn kênh vào **một** nguồn, nên không thể nâng riêng iPad mà không
nâng kèm ba kênh dễ. Tách theo kênh ở nhánh train là điều kiện để cân lại được.

### 40.7 Bốn giả thuyết bị bác trong cùng ngày

| Giả thuyết | Bác bằng |
|---|---|
| Chỉnh `live_min` là đủ | Hai miền đẩy phân bố ngược nhau: board BPCER 0,016 / APCER 0,524, `unique_pair` BPCER 0,459 / APCER 0,144 |
| `sat_mean` làm cổng | AUC 1,0000 trong cùng một phòng, nhưng `toi1209` (thật, văn phòng) sat 0,282–0,376 nằm trong dải giả 0,131–0,413 |
| Lượng tử INT8 làm hỏng | float APCER 0,238 so với INT8 0,286, trong nhiễu của 21 mẫu |
| Độ phân giải OV5640 xoá vết chụp lại | §40.4, không nguồn nào sụt |

## 41. Trọng số nhập từ minivision ở crop 2,7× — chấm trên khung board đúng như firmware, 16/09

Hai run nhập bằng `import_minifasnet.py` từ `2.7_80x80_MiniFASNetV2.pth` (KẾ HOẠCH §3):
`20260916-0728_f20a94a_ec4799` giữ PReLU gốc, `20260916-0729_f20a94a_cc06da` thay ReLU. Cả hai
đi hết thang `30_quantize.sh`; `op_check` chặn run PReLU đúng luật (PRELU ×33 không có trong
resolver), run ReLU qua với 4 PAD tham chiếu.

### 41.1 Bộ khung và cách chấm

87 khung của `raw/device/ov5640` có nhãn và có mặt do detector `20260831-1616` tìm ra:

| Nhãn | Phiên | Khung |
|---|---|---|
| thật (62) | `live1309` 7 · `p2that` 4 · `s20260911a` 11 · `b` 2 · `c` 2 · `d` 36 | 62 |
| giả (25) | `spoof1309` 007–016, 019–029 (ảnh thẻ trên điện thoại) 21 · `p2gia` 4 | 25 |

Nhãn theo §40.1: `spoof1309_000–006` là thật, `017–018` bỏ. Cách chấm mô phỏng đúng đường
của board thay vì đường của shard: ô vuông theo `fitted()` của `preproc.cpp` ở 2,7× (đối chiếu
với `fitted_box` bên ML: **0/87 lệch**), lấy mẫu lại **trung bình vùng nguyên** đúng `cell_bounds`
+ `area_rows` của `pixels.cpp`, lượng tử `rint(v/255/scale) + zp`, chạy bằng chính file
`.tflite` trên `models.lock.json`. Điểm = softmax lớp sống trên 3 lớp.

### 41.2 Bốn file, một bảng

| File | AUC | p5 thật − p95 giả | thật thấp nhất | giả cao nhất | thật bị loại khi chặn hết giả |
|---|---|---|---|---|---|
| PReLU Q0 FP32 | 1,0000 | +0,473 | 0,342 | 0,022 | **0/62** |
| PReLU Q1 INT8 | 1,0000 | +0,322 | 0,234 | 0,050 | **0/62** |
| ReLU Q0 FP32 | 0,9981 | +0,146 | 0,054 | 0,102 | 3/62 |
| **ReLU Q1 INT8** (đang nạp) | 0,9974 | +0,127 | 0,032 | 0,078 | **3/62** |

INT8 thu khe của PReLU từ 0,473 xuống 0,322 nhưng không đổi thứ tự. Ba mặt ReLU mất là
`s20260911d_052` (0,032), `s20260911d_033` (0,039), `s20260911c_001` (0,066) — cả ba đứng
**dưới** giả cao nhất `spoof1309_007` (0,078), nên không ngưỡng nào cứu được; đây là việc của
model, không của ngưỡng. Cùng trọng số ở crop 1,0× (đo 15/09 trên 85 khung, ONNX gốc): AUC
0,9241, khe −0,041, 21/64 thật bị loại — tín hiệu nằm ở vành ngữ cảnh.

### 41.3 Quét ngưỡng trên INT8

| Ngưỡng | ReLU thật đậu | ReLU giả chặn | PReLU thật đậu | PReLU giả chặn |
|---|---|---|---|---|
| 0,04 | 60/62 | 24/25 | 62/62 | 24/25 |
| 0,06 | 60/62 | 24/25 | 62/62 | 25/25 |
| **0,08–0,14** | **59/62** | **25/25** | **62/62** | **25/25** |
| 0,16–0,22 | 58/62 | 25/25 | 62/62 | 25/25 |
| 0,24–0,30 | 58/62 | 25/25 | 60/62 | 25/25 |
| 0,50 | 55/62 | 25/25 | 53/62 | 25/25 |
| 0,70 | 49/62 | 25/25 | 44/62 | 25/25 |
| 0,75 | 48/62 | 25/25 | 43/62 | 25/25 |

Seed `live_min` chốt **120‰**: nằm trong dải chung 0,08–0,14 của cả hai run, biên tới giả cao
nhất 0,042 (ReLU) / 0,070 (PReLU), tới mặt thật kế tiếp 0,029 / 0,114. Ngưỡng 750‰ của model
cũ chặn oan 14/62 ở đây, vì model cũ dồn mặt thật sát 1,0 còn model này trải 0,15–1,0.

**Luật của kho gốc** (`test.py` minivision: argmax trên 3 lớp) trên cùng 87 khung: PReLU
INT8 đậu **56/62**, ReLU INT8 **57/62**, giả chặn 25/25 cả hai. Véc-tơ của mặt thật thấp
nhất là `[sống 0,234 · phát lại 0,757 · in 0,009]`: model dồn xác suất sang "phát lại" nhưng
vẫn cho p_sống gấp 5 lần giả cao nhất. Softmax 3 lớp không hiệu chỉnh cho OV5640; thứ tự
xếp hạng thì đúng. Ngưỡng trên p_sống chọn theo hai đám điểm của board vì thế giữ nhiều mặt
thật hơn luật argmax gốc.

### 41.4 Theo phiên, ReLU INT8

| Phiên | n | min | trung vị | max |
|---|---|---|---|---|
| `live1309` | 7 | 0,987 | 0,998 | 1,000 |
| `p2that` | 4 | 1,000 | 1,000 | 1,000 |
| `s20260911a` | 11 | 0,716 | 0,884 | 0,981 |
| `s20260911b` | 2 | 0,843 | 0,921 | 0,999 |
| `s20260911c` | 2 | 0,066 | 0,530 | 0,995 |
| `s20260911d` | 36 | 0,032 | 0,841 | 0,997 |
| `spoof1309` (giả) | 21 | 0,000 | 0,001 | 0,078 |
| `p2gia` (giả) | 4 | 0,001 | 0,006 | 0,037 |

Ba mặt thấp đều ở `s20260911c/d`, phiên dump lúc chỉnh cảm biến. Với PReLU INT8 cùng hai phiên
ấy có min 0,883 và 0,234.

### 41.5 Vì sao ReLU mất ba mặt, và hệ số PReLU nói gì

2.944 hệ số PReLU trên 33 lớp: trung vị |a| 0,012, p90 0,055, chỉ 4,1% vượt 0,1 — đủ nhỏ để
đổi sang ReLU không đổi thứ hạng (AUC 0,9974). Nhưng **66% hệ số âm**, và `conv1` — lớp có
nhiều phần tử nhất (40×40×32) — có trung vị |a| **0,133**, max **0,587**. Ở đó PReLU cho ra
giá trị dương từ đầu vào âm; ReLU cho 0. Đó là phần hàm mà ReLU không xấp xỉ được, và nó
cộng dồn thành ba mặt thật rớt. Cách khôi phục không dùng nhãn pool: distill run ReLU từ run
PReLU cùng kiến trúc trên ảnh không nhãn (đề xuất, chưa duyệt, chưa chạy).

Val pool của model này (test_split 4.032 mẫu, `host_bench`): ReLU FP32 AUC 0,7436 / EER 0,3179,
INT8 0,7368 / 0,3219. Pool và board **bất đồng** về model này ở mức 0,74 so với 0,997, đúng chiều
§14 đã đo: nhãn pool là thứ không được dùng để kéo model này đi.

### 41.6 Trên board — `bench_ai`, ReLU INT8, `models_0` gộp cả ba nhánh

| | Giá trị |
|---|---|
| `arena_big` dùng (spoof + recog) | **743.468 B**; spoof một mình cấp tới 670 KB |
| Hint 422.764 B của model cũ | `AllocateTensors` từ chối spoof ở 413 KB |
| File spoof trên `models_0` | 586 KB (model cũ 424 KB) |
| spoof, rảnh, 20 lần | **490,3 ms** (model cũ một backbone 234,0 ms) |
| spoof, có tải preview | 571,2 ms (+16,5%) |
| detect / recog rảnh | 231,7 / 459,4 ms, không đổi |
| Một mặt đi hết ba nhánh | 1.181,3 ms rảnh, 1.378,1 ms có tải |
| RAM nội trống sau nạp | 329 KB, PSRAM 6.865 KB |

Từng op của spoof (`latency.md` §9.1): CONV_2D 332 ms (67,6%), DEPTHWISE 93 ms, **PAD 33 ms
(6,7%)**, ADD 30 ms, FC 3 ms. Gấp 2,1 lần bản 12/09 vì 40,7 MMAC so với 24,6 MMAC, không vì PAD.

### 41.7 Ba mặt nằm ở `conv1` — đổi từng lớp một, rồi viết lại PReLU của nó bằng op esp-nn

Trên cùng 87 khung, float, đổi PReLU→ReLU theo nhóm lớp (run `0728` làm gốc):

| Biến thể | Số op PReLU | thật bị loại | p5 thật − p95 giả | thật min | giả max |
|---|---|---|---|---|---|
| Toàn PReLU | 33 | 0/62 | +0,473 | 0,342 | 0,022 |
| Toàn ReLU | 0 | 3/62 | +0,145 | 0,054 | 0,102 |
| **PReLU chỉ ở `conv1`** | 1 | **0/62** | **+0,423** | 0,245 | 0,026 |
| PReLU `conv1` + `conv2_dw` | 2 | 0/62 | +0,332 | 0,111 | 0,011 |
| PReLU cả tầng 1 (`conv1`…`conv_3`) | 12 | 0/62 | +0,652 | 0,609 | 0,040 |
| ReLU **chỉ ở `conv1`**, 32 lớp còn PReLU | 32 | **8/62** | +0,021 | 0,035 | 0,219 |

Đổi từng lớp một sang ReLU: 32 lớp không làm rơi mặt nào (khe xấu nhất +0,256 ở
`conv_3.model.1.conv`); riêng `conv1` làm rơi 8. Toàn bộ thiệt hại của ReLU nằm ở một lớp có
hệ số lớn và âm (§41.5).

`stem: split_prelu` (KẾ HOẠCH §3) viết lại PReLU của `conv1` **đúng hàm** bằng hai conv + hai
depthwise + ADD, toàn op esp-nn. Run `20260916-0854_bcf7a40_e97321`; parity với "PReLU chỉ ở
`conv1`" trên đầu vào ngẫu nhiên **7,2e-7**. `op_check`: 70 op, 66 esp-nn, PAD ×4 tham chiếu,
**không PRELU**.

| File `0854` | AUC | p5 thật − p95 giả | thật min | giả max | thật bị loại khi chặn hết giả |
|---|---|---|---|---|---|
| Q0 FP32 | 1,0000 | +0,425 | 0,246 | 0,026 | **0/62** |
| **Q1 INT8** (lên lock) | **1,0000** | **+0,368** | 0,172 | 0,033 | **0/62** |

Trên board (`bench_ai`): spoof **535,3 ms** rảnh, 624,1 ms có tải; `arena_big` dùng **744.428 B**,
spoof một mình 671 KB (`latency.md` §9.3, `arena.md` §10).

Quét ngưỡng INT8: **0,04–0,16 giữ 62/62 và chặn 25/25**; 0,18–0,28 còn 61/62. Seed 120‰ đứng
giữa dải, biên 0,087 tới giả cao nhất (`p2gia_003`) và 0,052 tới mặt thật thấp nhất
(`s20260911a_006`). Ở 0,75 vẫn chặn oan 15/62 — ngưỡng cũ không dùng được với model này dù ở
bản nào. Pool test_split 4.032 mẫu: FP32 AUC 0,7504, INT8 0,7590 — pool vẫn bất đồng với model
như §41.5, và không phải thước để chọn.

### 41.8 Chấm run `0854` trên các tập lớn có sẵn — float, ngưỡng 0,12 và 0,50

Cùng model, cùng view 2,7× từ shard (đường JPEG của shard, không phải đường board). Ngưỡng 0,12
là seed của board; 0,50 để thấy độ dốc.

| Tập | n | thật | giả | AUC | EER | thật đậu @0,12 | giả chặn @0,12 | thật đậu @0,50 | giả chặn @0,50 |
|---|---|---|---|---|---|---|---|---|---|
| **OV5640 board, INT8 (§41.7)** | 87 | 62 | 25 | **1,0000** | 0 | **1,000** | **1,000** | 0,871 | 1,000 |
| pool `test:10:` | 39.072 | 10.580 | 28.492 | 0,7507 | 0,3260 | 0,941 | 0,314 | 0,851 | 0,478 |
| NUAA | 5.110 | 3.362 | 1.748 | **0,9949** | **0,0378** | 0,955 | 0,969 | 0,789 | 0,997 |
| LCC-FASD `evaluation` | 7.555 | 314 | 7.241 | 0,8573 | 0,2190 | 0,987 | 0,218 | 0,959 | 0,399 |
| `unique/val` thật | 360 | 360 | 0 | — | — | 1,000 | — | 1,000 | — |
| `unique/val` phát lại | 356 | 0 | 356 | — | — | — | 0,680 | — | 0,815 |
| SynthASpoof bonafide | 2.000 | 2.000 | 0 | — | — | 0,964 | — | 0,897 | — |
| SynthASpoof in | 2.000 | 0 | 2.000 | — | — | — | 0,696 | — | 0,885 |
| SynthASpoof iPad | 2.000 | 0 | 2.000 | — | — | — | 0,236 | — | 0,420 |
| SynthASpoof Samsung | 2.000 | 0 | 2.000 | — | — | — | 0,644 | — | 0,812 |
| Axon mặt nạ giấy 3D | 288 | 0 | 288 | — | — | — | 0,170 | — | 0,236 |
| Axon cutout | 120 | 0 | 120 | — | — | — | 0,483 | — | 0,658 |
| Axon mặt nạ latex | 80 | 0 | 80 | — | — | — | 0,013 | — | 0,013 |

Đọc bảng: model **rất tốt trên OV5640 và NUAA** (hai bộ ảnh camera thật, độ phân giải thấp),
và **không phải bộ dò vạn năng**: ở ngưỡng 0,12 nó cho lọt 32% phát lại của `unique`, 76% iPad
của SynthASpoof, 83% mặt nạ giấy và 99% mặt nạ latex (mặt nạ nằm ngoài ba lớp in/sống/phát lại
của nó). Pool CelebA thì bất đồng hẳn (AUC 0,75). Ngưỡng 0,12 là chỗ tách hai đám điểm **của
board**; đem sang camera khác thì hai đám chồng lên nhau. Bộ giả của board mới có 25 khung từ
hai phiên, nên bảng này là lời nhắc đúng lúc: thu thêm đòn tấn công bằng chính OV5640 trước
khi nói gì về độ phủ.

**`phone_eval` (111 khung điện thoại 1280×720, qua detector, `--frames`)**: AUC 0,8203. Ở 0,12:
`attack_xa` 20/20 chặn, `attack_gan` 3/3 chặn, **`attack_anh` 0/12 chặn** (ảnh in, mặt 228–245 px,
crop đủ 2,7×); `live_rat_xa` 20/20, `live_xa` 19/20, `live_kho` 12/12 đậu, **`live_gan` 0/12 và
`live_vua` 0/12 đậu**. `live_gan` có mặt 686–700 px trong khung cao 720 nên crop chỉ đạt 1,03×
— đúng kiểu hỏng của 1,0× ở §41.2; `live_vua` đạt 2,06× vẫn rớt, trong khi trên board các mặt
185–270 px (crop 1,2–1,7×) đậu 0,98+. Khác camera là khác miền; số của `phone_eval` không suy
ra board, nhưng `attack_anh` lọt trọn là điểm yếu **ảnh in cỡ vừa** cần một phiên chụp bằng
OV5640 để kiểm.

### 41.9 Ba model có sẵn khác, cùng 87 khung, cùng ô vuông của board — float

| Model | Train trên | Tiền xử lý đúng | Crop | AUC | thật bị loại khi chặn hết giả | p5 thật − p95 giả |
|---|---|---|---|---|---|---|
| minivision V2 2,7× PReLU (đối chứng, run `0728`) | bộ riêng | RGB [0,1] (đã gấp) | vuông 2,7× | 1,0000 | 0/62 | +0,473 |
| **minivision V1SE 4,0×** (`4_0_0_80x80_MiniFASNetV1SE.pth`, sha256 `84ee1d37d96894d5…`) | bộ riêng | **BGR 0–255** | vuông 4,0× | **1,0000** | **0/62** | **+0,553** |
| minivision V1SE 4,0× | | BGR 0–255 | vuông 2,7× | 1,0000 | 0/62 | +0,525 |
| minivision V1SE 4,0× | | BGR 0–255 | chữ nhật 4,0× kiểu `CropImage` gốc | 1,0000 | 0/62 | +0,022 |
| minivision V1SE 4,0× | | RGB 0–255 hoặc chia 255 | vuông 4,0× | 0,83–0,996 | 5–43/62 | ≤ +0,220 |
| **Ghép V2 2,7× + V1SE 4,0×** (tổng softmax như `test.py` gốc) | | | | **1,0000** | **0/62** | **+0,566**, thật min 0,443 |
| hairymax `bin_1.5_128` | CelebA-Spoof | BGR/255 | vuông 1,5× | 0,9858 | 6/62 | −0,009 |
| hairymax `print-replay_1.5_128` | CelebA-Spoof | BGR/255 | vuông 1,5× | 0,9032 | 34/62 | −0,261 |
| hairymax `bin_128` / `print-replay_128` | CelebA-Spoof | BGR/255 | vuông 1,0× | 0,39 / 0,59 | 62 / 47/62 | < −0,6 |

Ba điều đọc ra:
- **V1SE 4,0× của minivision là ứng viên thứ hai**, khe rộng hơn V2 (+0,553 so với +0,473) và ghép
  hai model rộng nhất (+0,566, mặt thật thấp nhất 0,443). Cùng bẫy tiền xử lý với V2: model card
  nói chia 255, thực tế cần **BGR 0–255**, sai là mất 39–43/62 mặt thật. Giá: kiến trúc có SE
  (`MEAN`, `MUL`, `SIGMOID`) và PReLU, cùng cỡ 1,8M nên 🔬 cỡ 500 ms nữa nếu ghép; chưa export.
- Ô vuông trượt của board **thắng hẳn** quy tắc chữ nhật kéo giãn của kho gốc trên cả hai model
  (+0,553 so với +0,022): kéo giãn phá tỉ lệ viền máy.
- Hai model của hairymax **train trên CelebA-Spoof** thì hỏng đúng như model tự train của mình
  (§14, §41.8): CelebA là nguồn của vấn đề, không phải kiến trúc hay thủ thuật train.

**Đợt hai, 16/09 chiều: quét thêm 12 model công khai**, cùng 87 khung, cùng ô vuông board, float,
đúng tiền xử lý tài liệu ghi (chỗ nào tài liệu thiếu thì thử các biến thể và ghi rõ là đoán):

| Model | Nguồn / train | Cỡ | Đầu vào | Crop tốt nhất | AUC | thật bị loại | khe |
|---|---|---|---|---|---|---|---|
| Faceplugin `fr_liveness.onnx` | SDK thương mại, JS; train không rõ | 1,89 MB | 128, RGB 0–255, 3 lớp, crop 2,7× | 2,7× | 0,9981 | **3/62** | +0,352 |
| ModelScope `cv_manual_face-liveness_flrgb` (Alibaba) | dữ liệu riêng | 1,36 MB | 112, mở 96/112 mỗi bên ≈ 2,7× rồi cắt giữa 112/128; chuẩn hoá và chỉ số sống **đoán** ((x−127,5)/128, RGB, live=1) | 2,7× | 0,9961 | **2/62** | +0,093 |
| OpenVINO OMZ `anti-spoof-mn3` (MobileNetV3, kprokofi) | CelebA-Spoof | 12,3 MB | 128, RGB, mean/scale riêng | 1,0× | 0,9613 | 9/62 | −0,153 |
| HF `hoangnguyenduc3009/face-liveness-vit` | CelebA-Spoof | 2,1 MB | 224, ImageNet | — | 0,19–0,51 | 62/62 | < −0,7 |
| `abbas1123/vision-liveness-service` MobileNetV3 | LFW + giả **tổng hợp** | 6,1 MB | 160, ImageNet | 1,3× | 0,7942 | 42/62 | −0,118 |
| DeePixBiS (`Saiyam26`) | NUAA 863 ảnh | 13 MB | 224, (x/255−0,5)/0,5 | 1,0× | 0,7910 | 31/62 | −0,405 |
| HF `thusinh1969/BrightoSV_AntiSpoof_V1.5-SE` | — | 1,9 MB | — | không tải được: repo gated | — | — | — |
| HF `nguyenkhoa/mobilevitv2_Liveness_detection` | không rõ | 17,7 MB | 256 | chưa chấm: cần `transformers` | — | — | — |
| HF `litert-community/Silent-Face-Anti-Spoofing-LiteRT`, `QingHeYang/…-onnx`, `AI-DaBingGe/SilentFAS` | minivision đóng gói lại | — | — | cùng trọng số đã chấm | — | — | — |
| HF ViT-base / DINOv2 liveness (`nguyenkhoa`, `jdp8`, `Molkaatb`) | CelebA | 343 MB | 224 | không chấm: ngoài cỡ board 30 lần | — | — | — |

Đọc ra: trong 15 model công khai đã sờ tới, **chỉ hai model của minivision giữ trọn 62 mặt thật**;
Faceplugin và Alibaba đứng ngay sau (2–3 mặt), đều dùng crop ngữ cảnh ~2,7× — một xác nhận độc lập
thứ ba cho §41.2. Mọi model train trên CelebA-Spoof (hairymax, OMZ, ViT) và trên NUAA nhỏ hay giả
tổng hợp đều hỏng trên OV5640. Không còn ứng viên công khai nào chưa thử trong cỡ board.

**V1SE 4,0× và bản ghép trên các tập lớn** (float, view wide 2,7× của shard, cùng cột với §41.8; V2 ở
đây là run `0728` PReLU gốc, không phải `0854`):

| Tập | V2 PReLU: AUC · giả chặn @0,12 | V1SE: AUC · giả chặn @0,12 | Ghép: AUC · giả chặn @0,12 |
|---|---|---|---|
| pool `test:10:` | 0,7994 · 0,445 | **0,8208** · 0,415 | 0,8169 · 0,391 |
| NUAA | 0,9998 · 0,998 | 0,9999 · 0,999 | **1,0000** · 0,998 |
| LCC `evaluation` | 0,8855 · 0,350 | 0,8720 · 0,333 | 0,8877 · 0,297 |
| `unique` phát lại | — · 0,806 | — · **0,817** | — · 0,806 |
| SynthASpoof in / iPad / Samsung | 0,862 / 0,233 / 0,733 | 0,863 / 0,228 / 0,712 | 0,853 / 0,204 / 0,698 |
| Axon giấy 3D / cutout / latex | 0,191 / 0,617 / 0,000 | 0,146 / 0,542 / 0,000 | 0,160 / 0,542 / 0,000 |
| `phone_eval` `attack_anh` chặn | 8/12 | **12/12** | 10/12 |
| `phone_eval` `live_xa` đậu | 4/20 | **20/20** | 20/20 |

Thật đậu @0,12 xấp xỉ nhau ở mọi tập (0,90–1,00). V1SE **ngang V2** trên tập lớn, hơn ở ảnh in cỡ
vừa của `phone_eval`; bản ghép không hơn hai model đơn ở đâu ngoài biên trên board. Không đáng
trả gấp đôi latency.

**PReLU so với ReLU trên tập lớn — cái mà 87 khung không thấy.** Cùng trọng số, run `0728` PReLU
và run `0854` (stem tách, 32 lớp ReLU) đều 62/62 · 25/25 trên board, nhưng trên tập lớn:

| Tập | `0854` stem tách | `0728` PReLU đủ |
|---|---|---|
| NUAA EER | 0,0378 | **0,0051** |
| LCC AUC · giả chặn @0,12 | 0,8573 · 0,218 | **0,8855 · 0,350** |
| `unique` phát lại chặn @0,12 | 0,680 | **0,806** |
| SynthASpoof in / Samsung chặn @0,12 | 0,696 / 0,644 | **0,862 / 0,733** |
| pool AUC | 0,7507 | 0,7994 |

32 lớp ReLU còn lại **trả giá bằng độ tổng quát** ngoài miền board, dù bộ 25 khung giả của board
không lộ ra. Phép tách của `conv1` áp được cho mọi lớp PReLU, vì lớp kế tiếp luôn tuyến tính:
depthwise thì theo kênh, còn 1×1 `project` thì hấp thụ −a vào cột trọng số (W·diag(a)). Mỗi lớp
tách tốn thêm một conv trước và một conv sau, nên chỉ đáng cho vài lớp; chọn lớp nào cần một
lượt đổi-từng-lớp trên chính các tập trên (chưa chạy).

### 41.10 Chuẩn bị distill (ADR-0003): teacher nhìn pipeline train của mình ra sao

Trước khi bấm run, cho teacher (`0728`, PReLU) chấm 30 lô của chính pipeline train (view wide,
thu 81→80), tắt từng augment một. Số là trung bình p_sống trên ảnh **nhãn thật của pool**:

| Cấu hình augment | p_sống thật | thật bị teacher gọi giả (< 0,5) | p_sống giả |
|---|---|---|---|
| đủ như config | 0,419 | **59%** | 0,160 |
| không augment | 0,775 | 19% | 0,180 |
| **tắt riêng photometric** | **0,775** | **20%** | 0,267 |
| tắt riêng recompress | 0,422 | 60% | 0,121 |
| tắt riêng crop_scale | 0,424 | 59% | 0,154 |
| tắt riêng occlusion | 0,444 | 55% | 0,168 |
| tắt roll + translate | 0,473 | 52% | 0,157 |

Một khối gây toàn bộ chênh lệch: **photometric** (Poisson-Gauss, cân trắng, vignette, mờ chuyển
động, phơi sáng). Teacher coi ảnh mờ và nhiễu là giả — đúng hướng ba mặt thật mờ nhất của board
nằm thấp (§41.4). Distill với mục tiêu ấy là dạy student "mờ ⇒ giả", nên `photometric_probability`
về 0 trong `minifasnet_distill.yaml`. 19% mặt thật pool bị teacher gọi giả **trên ảnh sạch** là
bất đồng giữa nhãn CelebA và teacher (§41.5), không phải lỗi pipeline.

#### Dải crop: board đứng ở đâu, pool cho được bao nhiêu

`kFaceScale` là 2,7 nhưng `fitted()` kẹp ô vuông vào khung, nên **scale đạt được** phụ thuộc cỡ mặt.
Đo trên 87 khung:

| | n | min | p10 | trung vị | p90 | max |
|---|---|---|---|---|---|---|
| mặt thật | 62 | 1,62 | 2,02 | **2,22** | 2,67 | 2,69 |
| khung giả | 25 | 0,76 | 0,97 | **1,50** | 1,61 | 1,66 |

Hai dải **gần như rời nhau** (thật min 1,62 so với giả max 1,66) vì điện thoại tấn công đưa sát ống
kính nên mặt to và ô vuông bị kẹp. Đây là một confound của bộ 25 khung giả hiện có, phải ghi ra: một
phần khe +0,368 có thể đến từ "mặt to thì ít ngữ cảnh" chứ không chỉ từ viền máy. Đòn tấn công ở xa
là phép bác bỏ còn thiếu.

Pool cho được bao nhiêu trong hai dải ấy (đo trên chính pipeline train):

| Nguồn | trung vị `wide_scale` | ≥ 2,0× |
|---|---|---|
| CelebA (`train:*`) | 1,84 | **0,39** |
| `unique_live` / `unique_replay` | 1,55 / 1,48 | 0,11 / 0,13 |
| `lcc_training` | 1,22 | 0,00 |
| SynthASpoof (bonafide, ipad, print) | 1,24–1,29 | 0,00 |

Chỉ CelebA có ảnh đủ rộng, vì các nguồn kia đã là crop mặt sẵn. Mà loader cấp **một slot luồng mỗi
thư mục**, nên split 16 slot cũ pha loãng CelebA còn 1/16: trung vị tụt xuống 1,34 và chỉ **13%** mẫu
rơi vào dải mặt thật của board — student sẽ học hàm của teacher ở đúng chỗ board **không** đứng.

| Split | trung vị | trong dải thật của board [2,0; 2,7] | trong dải giả [0,7; 1,7] |
|---|---|---|---|
| 16 slot (bản đầu) | 1,34 | 0,13 | 0,76 |
| CelebA ×6 + lcc + 3 synth + unique | 1,41 | 0,16 | 0,68 |
| **CelebA ×6 + `unique_live` + `unique_replay`** | **1,71** | **0,28** | **0,49** |
| chỉ CelebA | 1,72 | 0,29 | 0,66 |

Chốt dòng in đậm: phủ cả hai dải của board, 0,28 so với 0,13 của bản đầu. Trần là 0,29 — giới hạn của
ảnh nguồn, không sửa bằng cấu hình được, vì `crop_scale` chỉ thu hẹp chứ không nới rộng được ô vuông
đã lưu trong shard.

Thêm một số phải ghi: trên `val_split`, teacher **càng nhiều ngữ cảnh càng lệch nhãn pool** — AUC so
với nhãn CelebA là 0,876 ở dải [1,0; 1,2) nhưng **0,543** ở [2,5; 2,7). Hai cách đọc: teacher lẫn ở
ảnh chụp rộng, hoặc nhãn CelebA ở đó là nhãn phong cách ảnh (§41.5). Phép đo này không tách được hai
khả năng; thước quyết định vẫn là 87 khung của board.

#### Phủ đều cả dải, không chỉ một góc

Chọn split mới vẫn chưa đủ: `crop_scale` bốc `target` **đều trên cả dải rồi mới kẹp** bằng
`min(target, wide_scale)`, nên mọi ảnh rộng đều dồn về đúng trần của nó và phần dải xa bị bỏ trống,
còn sàn 1,2 thì **không bao giờ chạm dải 0,76–1,2 của khung giả trên board**. `scale_target()` thay
bằng cách bốc **trong đúng khoảng từng ảnh có**, `low + (ceiling − low)·u^(1/bias)`, nên không lần
bốc nào bị phí; `bias > 1` kéo về phía rộng, là đầu khan hiếm.

Tỉ lệ mẫu theo ô, so với hai phân bố của board (ô đều lý tưởng = 0,14):

| Cấu hình | 0,7–1,0 | 1,0–1,3 | 1,3–1,6 | 1,6–1,9 | 1,9–2,2 | 2,2–2,5 | 2,5–2,8 | lệch chuẩn |
|---|---|---|---|---|---|---|---|---|
| board mặt thật | 0,00 | 0,00 | 0,00 | 0,02 | 0,29 | 0,40 | 0,29 | |
| board khung giả | 0,16 | 0,16 | 0,08 | 0,60 | 0,00 | 0,00 | 0,00 | |
| `[1,2; 2,7]` p 0,5 (bản đầu) | 0,03 | 0,14 | 0,25 | 0,24 | 0,14 | 0,09 | 0,12 | 0,072 |
| `[0,75; 2,7]` p 1,0 bias 1 | 0,29 | 0,27 | 0,19 | 0,12 | 0,07 | 0,04 | 0,02 | 0,102 |
| `[0,75; 2,7]` p 1,0 bias 3 | 0,08 | 0,23 | 0,24 | 0,20 | 0,11 | 0,09 | 0,05 | 0,073 |
| **`[0,75; 2,7]` p 1,0 bias 4** | **0,06** | **0,20** | **0,24** | **0,21** | **0,13** | **0,10** | **0,06** | **0,068** |
| `[0,75; 2,7]` p 1,0 bias 6 | 0,04 | 0,17 | 0,23 | 0,23 | 0,13 | 0,12 | 0,09 | 0,065 |

Chốt bias 4: cả hai đầu đều ≥ 0,06, không đầu nào bỏ trống. bias 6 phủ đầu rộng tốt hơn nhưng bỏ
đói đầu gần, mà đó là chỗ **khung giả của board** đứng.

**Thứ augment này làm được và không làm được.** Nó cho student thấy **ảnh giả ở mọi cự ly**, kể cả
1,9–2,7× mà 25 khung giả của board chưa bao giờ có (21% mẫu giả sau augment nằm trên 1,9×) — đó là
phần giá trị thật. Nhưng nó **không** xoá được confound của bộ đo: lệch phân bố scale giữa hai lớp
trong pool chỉ giảm từ 0,281 xuống 0,263 (L1 trên 7 ô), vì scale lưu trong shard vốn khác nhau theo
nguồn. Confound của 87 khung board chỉ đóng được bằng **đòn tấn công chụp ở xa**, không bằng augment.

Ba run bỏ dở: `20260916-1011` (photometric bật) dừng ở epoch 3, KL val 3,50 → 4,71 → 1,62 → 1,13;
`20260916-1029` (photometric tắt, split cũ) dừng ở epoch 1; `20260916-1043` (split mới, augment cũ)
dừng ở epoch 9, KL val 3,34 → 0,697 và **vẫn đang giảm đều** — 20 epoch có thể chưa tới đáy, đó là
lý do `resume` nằm trong quy trình. Khoảng 1,8 phút một epoch với split mới.

## 42. Student width 32 distill từ trọng số nhập — ADR-0003, 16/09

`minifasnet_v2_se` width 32, một backbone trên view ngữ cảnh 2,7×, 81×81, ba lớp, distill từ run
`20260916-0728` (teacher PReLU, float, host) bằng KL·T² ở T = 4, **không đọc nhãn**. Run
`20260916-1109_00e506a_73d457`, 40 epoch, KL val 3,35 → 0,440.

### 42.1 Bộ op: sạch hơn cả bản đang nạp

| | ADD | AVG_POOL | CONV_2D | DEPTHWISE | FC | MUL | ngoài esp-nn |
|---|---|---|---|---|---|---|---|
| `0854` đang nạp | 12 | — | 32 | 17 | 2 | — | **PAD ×4** |
| student `1109` | 7 | 10 | 42 | 12 | 2 | 20 | **không có** |

81×81 lẻ ở mọi stride-2 gấp PAD vào tích chập, đúng như §3 lớp 1 thiết kế.

### 42.2 Trên board, 87 khung, INT8 đã căn bias

| | `0854` | student `1109` |
|---|---|---|
| mặt thật giữ / khung giả chặn | 62/62 · 25/25 | **62/62 · 25/25** |
| AUC | 1,0000 | 1,0000 |
| khe logit p5–p95 | 4,17 = **53 nấc INT8** | 3,83 = **49 nấc** |
| cửa sổ ngưỡng | 0,026–0,246 = 220‰ | **0,316–0,636 = 320‰** |
| `spoof1309` màn điện thoại, cao nhất | 0,050 | 0,209 |
| `p2gia` màn điện thoại thứ hai kề ống kính, cao nhất | 0,033 | 0,316 |
| mặt thật thấp nhất | 0,172 | 0,636 |

Ngưỡng vận hành **0,50**, biên hai phía 0,184 và 0,136.

### 42.3 Trên board: tài nguyên

| | `0854` | student |
|---|---|---|
| spoof rảnh / có tải preview | 535,3 / 624,1 ms | **234,1 / 273,8 ms** |
| một lượt ba nhánh | 1.181 ms | **925 ms** |
| `arena_big` | 744.428 B | **422.764 B** |
| file trên `models_0` | 586 KB | **425 KB** |
| MMAC | 42,6 | **24,6** |

🔬 Cộng theo `kStableDetects = 2` thì một lượt chấm công là 1.460 ms so với 1.159 ms, chưa đo đầu-cuối.

### 42.4 Tập ngoài, mỗi model ở điểm vận hành riêng

| Tập | `0854` | student |
|---|---|---|
| pool `test:10:` AUC · thật qua · giả chặn | 0,752 · 96,2% · 26,3% | **0,774** · 96,4% · 26,1% |
| NUAA | 0,999 · 99,9% · **96,7%** | 0,901 · 93,7% · 70,0% |
| LCC eval | 0,826 · 99,0% · 16,3% | **0,870** · 98,4% · **19,4%** |
| `unique` phát lại | — · — · 66,3% | — · — · **72,8%** |
| SynthASpoof bonafide | — · 97,1% · — | — · **98,2%** · — |
| SynthASpoof in | — · — · **62,4%** | — · — · 56,0% |
| SynthASpoof iPad | — · — · 23,8% | — · — · **50,2%** |
| SynthASpoof Samsung | — · — · **73,5%** | — · — · 67,1% |
| `phone_eval` ACER | ~0,27 | **0,192** |
| `phone_eval` ảnh in `attack_anh` | 10/12 | **12/12** |

**Hình dạng của khác biệt**: student hơn ở **đòn màn hình** (iPad 50,2% so với 23,8%, `unique` phát lại
72,8% so với 66,3%) và kém ở **ảnh in** (NUAA 70,0% so với 96,7%).

### 42.5 Vì sao kém ở ảnh in — phép lọc thông thấp

Trên NUAA, `wide_scale` trung vị **2,59**, tức không thiếu ngữ cảnh. Điểm mặt thật hai bên như nhau
(0,985 so với 0,990); chênh nằm ở điểm ảnh in: teacher dìm xuống **0,000**, student để **0,177**.

Xoá dần chi tiết mịn rồi chấm lại:

| NUAA | teacher `0854` | student | chênh |
|---|---|---|---|
| ảnh nguyên | 1,000 | 0,971 | 0,028 |
| bỏ chi tiết < 2 px | 0,953 | 0,850 | 0,103 |
| bỏ chi tiết < 3 px | 0,854 | 0,852 | **0,002** |

Bỏ chi tiết dưới 3 px thì **hai model bằng nhau tuyệt đối**. Toàn bộ lợi thế của teacher với ảnh in
nằm ở kết cấu hạt mực và vân giấy, mà width 32 không đủ bộ lọc ở độ phân giải cao để mã hoá. Đây là
**trần năng lực**, không phải lỗi dữ liệu, hiệu chuẩn hay miền ảnh — cả ba đã bị bác bằng phép đo
riêng (§41.10, RGB565, KL theo miền).

### 42.6 Căn bias: cùng một quyết định, khác thang đọc

Cộng một hằng số vào logit lớp sống không đổi thứ tự, nên **0/87 khung đổi phán quyết** và khe logit
giữ nguyên 3,83. Nó chỉ dịch điểm vận hành khỏi đuôi phẳng của softmax, nơi `live_min` lưu theo phần
nghìn có quá ít nấc:

| | cửa sổ trước | cửa sổ sau khi căn |
|---|---|---|
| `0854` | 220‰ | 556‰ |
| student `1109` | **19‰** | **385‰** (float) · 320‰ (INT8) |

Hằng số **+4,5184** gấp vào `classifier.bias[0]`; bản chưa căn giữ ở `ckpt/best.uncalibrated.pth`.
Sau khi căn, `live_min` gieo **500‰** là con số tự nhiên cho mọi đời model về sau.

### 42.7 Giai đoạn kết cấu — đã thử và loại

Run `20260916-1251`, tiếp từ `1109`, epoch 40 → 52, thêm `synth_print`, `synth_ipad`, `lcc_training`
vào luồng đầu vào. Kết quả: SynthASpoof in 56,0% → 66,9%, `phone_eval` ACER 0,192 → 0,179, nhưng
**khe board 49 → 40 nấc (−18%)** và NUAA AUC 0,901 → 0,894. Đổi biên ở chỗ thiết bị chạy lấy vài
điểm ở tập không triển khai là lỗ, nên **giữ `1109`**. `1251` để lại làm đối chứng.

Cảnh báo cách đọc: watcher trong lúc train báo NUAA AUC 0,984–0,991 vì chỉ lấy 1.024 mẫu đầu, lệch
lớp; số đủ 5.110 mẫu mới đúng.

## 43. Quét đợt ba model công khai ngoài minivision, và nhập facenox — 18/09

Mục đích: tìm model có trọng số công khai, RGB một khung, cỡ board, **chưa có trong §41.9**, đem về
chấm cùng thước. Nguồn quét: HF (`anti-spoof`, `liveness`, `spoof`), GitHub (API + topic), ModelScope,
PaddleHub, các model zoo STM32 / NXP / Espressif / Sipeed, FeatherNet, CDCN. Loại ngay: mọi ViT /
DINOv2 / ResNet18 (≥ 44 MB), YOLOv8 "liveness", SDK thương mại nhị phân (KBY-AI, FaceOnLive,
MiniAiLive, Doubango, 3DiVi), ModelScope `flir` (IR) và `flxc` (nhấp màn hình), CDCN (không ai phát
hành trọng số), STM32 zoo (không có mục chống giả). Còn năm ứng viên:

| Model | Nguồn / train | Cỡ | Đầu vào | Tải |
|---|---|---|---|---|
| **facenox `face-antispoof-onnx`** (commit `fa6489f`) | MiniFASNetV2-SE retrain trên CelebA-Spoof, sống vs {in, phát lại}, bỏ mặt nạ | 1,9 MB ONNX · 0,47M tham số · **104 MMAC** | 128, RGB [0,1], crop 1,5× | sha `af2381b88f3876926…` |
| syaringan357 `FaceAntiSpoofing.tflite` | Deep Tree Learning (CVPR19), train không rõ | 4,1 MB | 256, RGB [0,1], 8 lá | sha `a980757d55e2835a2…` |
| zeusees HyperFAS `fas.h5` | MobileNet-0.5 Keras, 360k ảnh riêng + NUAA/CASIA/OULU/SiW | 3,7 MB · 0,86M | 224, BGR (x−127,5)/127,5, ô 1,2× | sha `db3014e5c16ad453d…` |
| pourfard M8 `w.onnx` | MobileNetV3-small, dữ liệu riêng, **không tài liệu tiền xử lý** | 6,5 MB | 256 | sha `78db60bf9500cd86a…` |
| trushkin-ilya FeatherNetA RGB (CASIA-SURF CeFA) | 0,35M, 80 MFLOP | — | 224 | **không tải được**: cả 3 link Drive trả 404 |

### 43.1 Trên 87 khung board, ô vuông `fitted_box`, lấy mẫu BOX của PIL, float

Harness này khác §41.1 ở phép lấy mẫu (PIL BOX thay cho trung bình vùng đúng `pixels.cpp`), nên có
đối chứng cùng harness: run `0728` (V2 PReLU, 2,7×) cho khe **+0,417** ở đây so với +0,473 ở §41.9.

| Model | crop tốt nhất | AUC | thật bị loại | p5 thật − p95 giả |
|---|---|---|---|---|
| đối chứng V2 PReLU `0728` 2,7× | 2,7× | 1,0000 | 0/62 | +0,417 |
| đối chứng `0854` stem tách, cùng harness | 2,7× · 2,0× · 1,5× | 1,0000 | 0/62 | +0,467 · +0,810 · +0,632 |
| **facenox, RGB** | **1,5×** | **1,0000** | **0/62** | **+0,819** (thật min 0,835, giả max 0,170) |
| facenox, RGB | 2,7× (crop của firmware) | 0,9890 | 5/62 | −0,071 |
| facenox, RGB | 1,0× | 0,9606 | 16/62 | −0,365 |
| DTN tflite | mọi crop | 0,12–0,25 | 55–62/62 | luật `spoof > 0,2` gốc chặn oan 58–60/62 thật |
| HyperFAS | 1,2× BGR (đúng tài liệu) | 0,9174 | 22/62 | −0,489 |
| pourfard M8 | tốt nhất trong 18 biến thể đoán | 0,9503 | 21/62 | −0,139 |

Đọc ra: **facenox là model đầu tiên ngoài minivision giữ trọn 62 mặt thật**, và khe của nó rộng
nhất trong mọi model đơn từng chấm, kể cả V1SE (+0,553 ở §41.9). Nhưng nó chỉ sống ở **crop 1,5×**
của chính nó; ở 2,7× của firmware mất 5/62. Ba model kia hỏng, không thử lại. Một quan sát phụ
cần ghi: `0854` ở 2,0× cho khe +0,810 so với +0,467 ở 2,7× trên bộ này — nhưng bộ 25 khung giả đều
kề ống kính nên crop của chúng không đổi khi hạ scale, chỉ crop mặt thật đổi; số này mang confound
§41.10 và không đủ để đề xuất đổi `kFaceScale`.

### 43.2 facenox trên các tập lớn, crop 1,5× cắt lại từ view wide của shard

Điểm vận hành riêng của nó: `p ≥ 0,5` (cột @0,5) và luật gốc của repo `logit_real − logit_spoof ≥ 0,5`
(cột @repo, tức `p ≥ 0,622`). Cột so sánh lấy từ §41.9 (V2 `0728`, V1SE, @0,12) và §42.4 (`0854`,
student `1109`, điểm vận hành riêng).

| Tập | facenox @0,5 · @repo | V1SE 4,0× | V2 `0728` | `0854` | student `1109` |
|---|---|---|---|---|---|
| NUAA AUC · giả chặn | **0,9994** · **1,000** · 1,000 | 0,9999 · 0,999 | 0,9998 · 0,998 | 0,999 · 0,967 | 0,901 · 0,700 |
| NUAA thật đậu | 0,894 · 0,851 | ~0,95 | 0,955 | 0,999 | 0,937 |
| LCC eval AUC · giả chặn | **0,895** · **0,707** · 0,746 | 0,872 · 0,333 | 0,886 · 0,350 | 0,826 · 0,163 | 0,870 · 0,194 |
| SynthASpoof in chặn | **0,907** · 0,931 | 0,863 | 0,862 | 0,624 | 0,560 |
| SynthASpoof iPad chặn | 0,190 · 0,226 | 0,228 | 0,233 | 0,238 | **0,502** |
| SynthASpoof Samsung chặn | **0,885** · 0,912 | 0,712 | 0,733 | 0,735 | 0,671 |
| SynthASpoof webcam chặn | 0,848 · 0,883 | — | — | — | — |
| SynthASpoof bonafide đậu | 0,983 · 0,981 | — | 0,964 | 0,971 | 0,982 |
| `unique` phát lại chặn | 0,742 · 0,772 | **0,817** | 0,806 | 0,663 | 0,728 |
| `unique` thật đậu | **0,756** · 0,744 ✗ | 1,000 | 1,000 | 1,000 | 1,000 |
| Axon mặt nạ giấy 3D / cutout / latex | 0,378 / 0,875 / 0,013 | 0,146 / 0,542 / 0 | 0,191 / 0,617 / 0 | — | — |
| Axon silicone / vải 3D / giấy bọc | 0,159 / 0,076 / 0,212 | — | — | — | — |
| `phone_eval` ảnh in `attack_anh` chặn | 9/12 · **11/12** | 12/12 | 8/12 | 10/12 | 12/12 |
| `phone_eval` điện thoại xa `attack_xa` chặn | **5/20** · 6/20 ✗ | — | 20/20 | — | — |
| `phone_eval` `live_xa` đậu | **11/20** · 9/20 ✗ | 20/20 | 4/20 | 19/20 | — |
| `phone_eval` `live_gan` / `live_vua` / `live_kho` / `live_rat_xa` đậu | 12/12 · 12/12 · 12/12 · 20/20 | — | 0/12 · 0/12 · 12/12 · 20/20 | — | — |
| pool `test:10:` AUC | 0,956 (miền train của nó) | 0,821 | 0,799 | 0,752 | 0,774 |

Hình dạng: facenox là **model chuyên ảnh in**: đứng đầu ở NUAA, SynthASpoof in, LCC, và không thua
mặt nạ giấy. Đổi lại nó **chặn oan** 24% selfie cầm tay của `unique` và 45% mặt thật ở xa, và **cho
lọt 75% điện thoại ở xa** (`attack_xa`), đúng chỗ V2 chặn 20/20. Nó không phải "toàn diện hơn"
V1SE: V1SE không mất một mặt thật nào ở đâu và chặn phát lại tốt hơn; facenox mua ảnh in bằng
mặt thật ở xa và điện thoại ở xa. Đặc điểm hợp với vai **teacher cho ảnh in** hơn là model nạp.

### 43.3 Nhập facenox thành run của nhánh

Checkpoint `models/best/98.20/best_model.pth` (2,97 MB, sha `290ad61b0ece12a42…`) là `MultiFTNet`:
classifier `MiniFASNetV2SE` dưới tiền tố `model.` cộng đầu phụ Fourier `FTGenerator` (128 → 128 → 64 →
1, ba conv 3×3). Config lưu kèm: `input_size 128`, `num_classes 2`, **`ft_weight 0.0`** — đầu FT có
trong đồ thị nhưng **không được train** ở checkpoint này. Recipe đọc từ mã của họ: CelebA-Spoof
`spoof_categories [[0], [1,2,3,7,8,9]]` (bỏ 4–6 mặt nạ giấy cắt và 10 mặt nạ 3D), ô 1,5× quanh hộp,
`RandomResizedCrop(scale 0.9–1.1)` + `ColorJitter(0.4, 0.4, 0.4, 0.1)`, ToTensor không chuẩn hoá,
SGD lr 0,1 mom 0,9 wd 5e-4, MultiStep [10, 15, 22, 30] γ 0,1, 50 epoch, dropout 0,75, val 20%
đạt 98,2%. Checkpoint train đầy đủ `models/checkpoints/minifasv2 (128x128)/checkpoint_best.pth`
(5,8 MB, có optimizer) cũng đã tải về.

`import_minifasnet.py` nhận `--source facenox`: bỏ tiền tố `model.`, bỏ `FTGenerator.*`,
`logits` → `prob`, không lật kênh, không nhân 255, hai lớp giữ nguyên thứ tự [sống, giả]. Port
`minifasnet_v2.py` thêm `squeeze_excite` (SE ở khối cuối của `conv_3/4/5`, sau `project`, trước cộng
residual, reduction 4, tên trường `se_module.fc1/bn1/fc2/bn2` như upstream). Hai run:

| Run | Biến thể | Parity | 87 khung, 1,5× | 87 khung, 2,7× |
|---|---|---|---|---|
| `20260918-0100_2613aa2_bc7535` | PReLU nguyên | 2,4e-6 với ONNX của họ | 0/62 · 25/25 · **+0,819** | 5/62 · −0,071 |
| `20260918-0100_2613aa2_55e1a6` | stem tách `conv1`, 32 lớp ReLU | 7e-7 với bản giữ PReLU ở `conv1` | 0/62 · 25/25 · +0,628 (float) · **+0,732 INT8** | 13/62 float · 14/62 INT8 |

Hệ số PReLU của họ: `conv1` median |a| 0,034, max 0,31; toàn mạng median 0,004, 59% âm — cùng
kiểu với minivision, nên stem tách áp được nguyên xi, giá là khe 0,819 → 0,628 (float).

**Bậc lượng tử Q1 của bản stem tách**: 644 KB INT8, op: `CONV_2D` ×39, `DEPTHWISE_CONV_2D` ×18, `ADD`
×13, `MUL` ×3, `FULLY_CONNECTED` ×2 (esp-nn); `PAD` ×4, **`LOGISTIC` ×3, `MEAN` ×3** tham chiếu, hai op
sau **chưa có trong resolver nhánh** nên `op_check` chặn, thang dừng ở đó đúng như thiết kế.

**Vì sao chưa lên board**: 104 MMAC gấp 2,4 lần teacher `0854` (42,6 MMAC, 535 ms) → 🔬 cỡ 1,3 s;
`conv_6_dw` 8×8 khoá vào 128 px nên không hạ độ phân giải được nếu không train lại; và nó cần
`kFaceScale` 1,5 thay 2,7 của firmware (KẾ HOẠCH §3), cộng hai op mới trong resolver. Cả ba đều là
đổi kiến trúc, phải qua §1.2. Giá trị ngay: một **teacher thứ hai chuyên ảnh in** giữ trọn mặt thật
của board, để distill vào student width 32 cùng với teacher minivision (chưa làm, cần ADR).

### 43.4 Ba model, ba trạng thái, cùng một thước — 87 khung và latency board

Mỗi model đi qua đúng một đường tối ưu: PReLU nguyên (float) → `stem: split_prelu`, 32 lớp ReLU
(float) → Q1 INT8. Harness §43.1, mỗi model ở crop của chính nó. V1SE đo cả 2,7× và 4,0×: **hai số
trùng nhau** ở bản stem tách và INT8 vì khung 480×320 đã kẹp ô vuông của mọi mặt ≥ 119 px về 320,
tức 4,0× và 2,7× là cùng một crop trên bộ này; chỉ bản PReLU khác (+0,442 so với +0,588) do vài mặt
nhỏ. V1SE cũng có thể chạy ở `kFaceScale` 2,7 hiện có của firmware mà không đổi gì.

Cả **chín** ô đều giữ 62/62 mặt thật và chặn 25/25 khung giả. Khe p5 thật − p95 giả:

| Model · crop | PReLU float | stem tách float | INT8 Q1 | INT8: thật min · giả max |
|---|---|---|---|---|
| V2 minivision · 2,7× (`0728` → `0854`) | +0,417 | +0,467 | +0,365 | 0,161 · 0,028 |
| **V1SE minivision · 2,7×** (`5d7b35` → `0ad0a8` → `0118`) | +0,442 | **+0,595** | **+0,559** | 0,073 · 0,003 |
| facenox · 1,5× (`bc7535` → `55e1a6` → `0100`) | **+0,819** | +0,628 | +0,732 | 0,259 · 0,165 |

| Model INT8 | MMAC | spoof rảnh | spoof có tải | arena_big | vừa cap 1,5 MB |
|---|---|---|---|---|---|
| V2 `0854` | 42,6 | 535 ms | 624 ms | 744 KB | ✅ |
| **V1SE `0118`** | 42,7 | **581 ms** | 677 ms | 749 KB | ✅ |
| facenox `0100` | 108,9 | 1.452 ms | 1.691 ms | **1.645 KB** | ❌ |

Latency và arena đo bằng `bench_ai` với resolver đăng ký tạm `LOGISTIC` + `MEAN` (`latency.md` §11).
Đọc ra: đường tối ưu **không đổi thứ tự** mặt thật/giả ở model nào; nó thu khe của V2 (0,467 → 0,365)
và của V1SE (0,595 → 0,559) chừng 6–22%, còn facenox INT8 lại rộng hơn bản float tách (0,628 → 0,732)
nhưng trả bằng mặt thật thấp nhất tụt 0,295 → 0,259. **V1SE INT8 có khe rộng gấp 1,5 lần V2 INT8 với
giá 46 ms**; facenox bị loại khỏi board bởi arena và 1,45 s, bất kể khe.

### 43.5 Ba model, ba trạng thái trên các tập lớn — `p_sống ≥ 0,5`, crop của từng model

Cùng đường cắt lại từ view wide của shard (§43.2), V2 và V1SE ở 2,7×, facenox ở 1,5×; `phone_eval`
qua detector rồi `fitted_box`. Cột: **P** = PReLU nguyên float, **T** = stem tách ReLU float,
**I** = INT8 Q1 của bản tách. Ngưỡng 0,5 chung cho mọi ô, chưa căn bias, nên các cột "thật đậu" đọc
kèm AUC: khác AUC là khác phân biệt, cùng AUC mà khác tỉ lệ đậu là lệch điểm vận hành.

**Giả bị chặn** (cao là tốt):

| Tập | V2 P | V2 T | V2 I | V1SE P | V1SE T | V1SE I | fx P | fx T | fx I |
|---|---|---|---|---|---|---|---|---|---|
| NUAA (AUC) | 1,0000 | 0,9993 | 0,9990 | 1,0000 | 0,9999 | 0,9999 | 0,9994 | 0,9980 | 0,9970 |
| NUAA | 1,000 | 0,998 | 0,997 | 1,000 | 0,999 | 0,999 | 1,000 | 1,000 | 1,000 |
| LCC eval (AUC) | **0,892** | 0,866 | 0,864 | 0,876 | 0,856 | 0,853 | **0,895** | 0,867 | 0,866 |
| LCC eval | 0,490 | 0,347 | 0,312 | 0,477 | 0,553 | 0,558 | **0,707** | 0,722 | **0,729** |
| SynthASpoof in | 0,953 | 0,889 | 0,880 | 0,955 | **0,972** | **0,970** | 0,907 | 0,670 | 0,649 |
| SynthASpoof iPad | 0,310 | 0,272 | 0,261 | 0,328 | 0,485 | **0,515** | 0,190 | 0,250 | 0,238 |
| SynthASpoof Samsung | 0,819 | 0,715 | 0,694 | 0,791 | 0,861 | **0,865** | **0,885** | 0,850 | 0,849 |
| SynthASpoof webcam | 0,841 | 0,839 | 0,836 | 0,890 | **0,938** | **0,938** | 0,848 | 0,862 | 0,875 |
| `unique` phát lại | 0,815 | 0,798 | 0,781 | **0,829** | 0,820 | 0,823 | 0,742 | 0,812 | 0,829 |
| Axon giấy 3D | 0,271 | 0,219 | 0,208 | 0,222 | 0,306 | 0,306 | **0,378** | 0,365 | 0,365 |
| Axon cutout | 0,742 | 0,583 | 0,567 | 0,725 | 0,675 | 0,692 | **0,875** | 0,833 | 0,800 |
| Axon latex / silicone / vải 3D | 0,04 / 0,00 / 0,03 | 0,01 / 0,01 / 0,05 | 0,01 / 0,01 / 0,05 | 0,01 / 0,00 / 0,09 | 0,05 / 0,01 / 0,14 | 0,06 / 0,02 / 0,14 | 0,01 / 0,16 / 0,08 | 0,06 / 0,27 / 0,11 | 0,06 / 0,26 / 0,12 |
| Axon phát lại màn / điện thoại | 0,91 / 0,94 | 0,84 / 0,93 | 0,82 / 0,91 | 0,89 / 0,78 | 0,89 / 0,81 | 0,89 / 0,85 | 0,80 / 0,94 | 0,87 / 0,96 | 0,87 / 0,96 |
| `phone_eval` ảnh in `attack_anh` | 12/12 | **0/12** | 1/12 | 12/12 | 12/12 | **12/12** | 9/12 | 8/12 | 3/12 |
| `phone_eval` điện thoại xa `attack_xa` | 20/20 | 20/20 | 20/20 | 20/20 | 20/20 | 20/20 | **5/20** | 13/20 | 15/20 |
| `phone_eval` `attack_gan` | 3/3 | 3/3 | 2/3 | 2/3 | 2/3 | 2/3 | 3/3 | 3/3 | 3/3 |

**Mặt thật đậu** (cao là tốt):

| Tập | V2 P | V2 T | V2 I | V1SE P | V1SE T | V1SE I | fx P | fx T | fx I |
|---|---|---|---|---|---|---|---|---|---|
| NUAA | 0,969 | 0,927 | 0,924 | 0,954 | 0,906 | 0,895 | 0,894 | 0,701 | 0,671 |
| LCC eval | 0,965 | 0,955 | 0,965 | 0,959 | 0,904 | 0,901 | 0,866 | 0,841 | 0,838 |
| SynthASpoof bonafide | 0,925 | 0,949 | 0,954 | 0,925 | 0,838 | 0,812 | **0,983** | 0,973 | 0,973 |
| `unique` thật | 0,983 | 1,000 | 1,000 | 0,967 | 1,000 | 1,000 | 0,756 | 0,722 | 0,739 |
| Axon selfie | 0,958 | 0,958 | 0,958 | 1,000 | 1,000 | 1,000 | 1,000 | 0,917 | 0,917 |
| `phone_eval` `live_xa` | 2/20 | 9/20 | 13/20 | 20/20 | 20/20 | **19/20** | 11/20 | 14/20 | 12/20 |
| `phone_eval` `live_gan` · `live_vua` | 0 · 0 | 0 · 0 | 0 · 0 | 0 · 0 | 0 · 0 | 0 · 0 | 12 · 12 | 0 · 12 | 0 · 12 |
| `phone_eval` `live_kho` · `live_rat_xa` | 12 · 20 | 12 · 20 | 12 · 20 | 12 · 20 | 12 · 20 | 12 · 20 | 12 · 20 | 12 · 20 | 12 · 20 |

**Đường tối ưu trả giá khác nhau ở ba model, và đó là kết quả chính của mục này:**

- **V2 trả giá đắt nhất.** Đổi 32 lớp sang ReLU làm LCC AUC 0,892 → 0,866, SynthASpoof in 0,953 →
  0,889, Samsung 0,819 → 0,715, và **ảnh in cỡ vừa từ 12/12 xuống 0/12**. INT8 sau đó gần như không
  đổi gì thêm. Chỗ mất là ở phép đổi kích hoạt, không ở lượng tử.
- **V1SE chịu phép đổi tốt nhất.** NUAA AUC không đổi, LCC AUC 0,876 → 0,856, còn mọi cột giả **tăng**
  (in 0,955 → 0,972, iPad 0,328 → 0,515, Samsung 0,791 → 0,861, webcam 0,890 → 0,938) trong khi ảnh in
  cỡ vừa giữ 12/12 và `live_xa` giữ 20/20. Cái nó trả là **điểm vận hành trượt xuống**: mặt thật đậu
  ở 0,5 tụt (NUAA 0,954 → 0,906, bonafide 0,925 → 0,838) với AUC gần nguyên, tức là lệch calib, đúng
  thứ bước căn bias §42.6 dịch lại được mà không đổi thứ tự.
- **facenox không chịu được phép đổi.** Mặt thật NUAA 0,894 → 0,701, SynthASpoof in 0,907 → 0,670,
  `live_gan` 12/12 → 0/12; INT8 còn kéo ảnh in cỡ vừa xuống 3/12. Thế mạnh ảnh in của nó nằm trong
  chính các hệ số PReLU, và bản phải nạp lên board không giữ được thế mạnh ấy.

Sau tối ưu, **V1SE INT8 hơn V2 INT8 ở mọi cột giả** trừ Axon cutout, và hơn hẳn ở mặt thật ở xa;
thua ở tỉ lệ thật đậu trên NUAA / bonafide / LCC ở ngưỡng 0,5 chưa căn. Cả ba đều không chống được mặt
nạ latex, silicone, vải — ngoài phạm vi nhánh (KẾ HOẠCH §3).

### 43.6 V1SE lên `models.lock.json` — căn bias, đường board, 18/09

Quyết định ở ADR-0004. Bước căn bias lộ một lỗi: `fold_live_bias` tìm khoá `prob.bias` hay
`classifier.bias`, mà lớp `prob` của port nhập theo upstream **không có bias**, nên hàm không gấp
gì, vẫn ghi checkpoint và báo thành công — INT8 sau "căn" cho số y hệt trước (thật min 0,073).
Sửa: port nhận `prob_bias`, importer khởi tạo bias 0, và hàm gấp **raise** khi không tìm thấy khoá.
Run nhập lại với `prob_bias: true` là `20260918-1050_aa7e463_e66877`; hằng số căn trên 87 khung là
**+5,0051** vào logit lớp sống, gấp vào `prob.bias`, bản chưa căn ở `ckpt/best.uncalibrated.pth`.

Chấm bằng đúng đường board của §41.1 (`fitted()` 2,7×, trung bình vùng nguyên theo `cell_bounds` +
`area_rows`, `rint(v/255/scale) + zp`), harness dựng lại và kiểm bằng hai mốc đã ghi ở §42.2:

| INT8 Q1, đường board | thật giữ · giả chặn | thật min | giả max | cửa sổ `live_min` | khe logit p5–p95 |
|---|---|---|---|---|---|
| `0854` V2 stem tách (mốc, §42.2) | 62/62 · 25/25 | 0,172 | 0,033 | 139‰ | 53 nấc |
| `1109` student đã căn (mốc, §42.2) | 62/62 · 25/25 | 0,636 | 0,316 | 320‰ | 49 nấc |
| **`1050` V1SE stem tách, đã căn** | **62/62 · 25/25** | **0,950** | **0,323** | **628‰** (0,323–0,950) | **84 nấc** = 6,93 logit |

Hai mốc trùng số §42.2 đến chữ số thứ ba, nên harness là đúng đường board. Khe logit của V1SE rộng
1,6 lần bản `0854` và 1,7 lần student; `live_min` **500‰** đang gieo nằm giữa cửa sổ với biên 0,450 về
phía mặt thật và 0,177 về phía giả, không cần đổi seed. p5 mặt thật 0,994, p95 giả 0,146.

Trên board sau khi nạp: app `aa7e463`, `arena_big` **748.544 B** (hint 748.524 làm tròn 16), spoof
dùng **675 của 731 KB**, `vision up: … live 0.500`. Latency không đo lại vì graph trùng `0118`
(`latency.md` §11: 581 ms rảnh, 677 ms có tải). Crop của firmware giữ `kFaceScale` 2,7: §43.4 cho
thấy 4,0× và 2,7× là cùng một ô trên khung 320 px.

### 43.7 Bước căn bias bị rút lại — tờ tiền lọt, và bộ khung căn chỉ có màn hình

Thử trực tiếp ngay sau khi nạp: **tờ tiền được gọi là sống**. Log 60 giây (bro giơ tiền, không khớp
ai, match ≤ 0,22): 19 lần chấm, điểm đã căn 0,41–0,99, tức **chưa căn 0,005–0,321**, 13/19 lần qua
0,5. Cơ chế: hằng số +5,0051 là điểm giữa log-odds của mặt thật thấp nhất (0,121) và khung giả cao
nhất (0,003) trong bộ căn, mà bộ căn chỉ có **màn điện thoại kề ống kính**, đòn dễ nhất với V1SE.
Mọi đòn "khó hơn màn hình" ở 0,015–0,32 vì thế bị kéo lên trên 0,5. Bản `0854` từng chặn tiền là
bản **chưa căn**; căn theo cùng quy tắc thì nó cũng lọt.

Hai điều nữa lộ ra khi soi bộ 87 khung qua **đúng cổng của firmware** (`square_fits` ô 1,0× nằm trọn
trong khung, mặt ≥ 100 px, `pipeline.cpp`):

| | qua cổng | bị chặn trước khi chấm |
|---|---|---|
| mặt thật (62) | 48 | 14: 12 sát mép, 2 dưới 100 px |
| khung giả (25) | **3** | **22** `spoof1309`/`p2gia`: điện thoại kề đến mức ô 1,0× tràn khung |

Tức 22/25 khung giả của bộ đo là khung kiosk **không bao giờ đưa vào model** — nó bảo "lùi lại".
Bộ đo vẫn đúng cho việc so model, nhưng **không dùng được làm bộ căn**: phía giả chỉ còn 3 khung,
đều 0,000. Và hai mặt thật thấp nhất của V1SE là `s20260911d_033` (nghiêng gần 90°, 0,121, qua cổng)
và `s20260911a_008` (mặt cắt cụt ở đáy, 0,159, bị cổng chặn); mặt thật thứ ba là **0,518**, p5 của
48 khung qua cổng là 0,545.

Đặt cạnh nhau ở thang **chưa căn**: tờ tiền ≤ 0,321 (19 lần chấm), màn hình ≤ 0,003, mặt thật qua cổng
≥ 0,518 trừ một khung nghiêng 90°. **`live_min` 500‰ đang gieo nằm đúng giữa mà không cần hằng số
nào**, nên V1SE nạp **hằng số 0**: `ckpt/best.pth` trả về bản chưa căn, xuất lại INT8 602,6 KB
(sha `71ec3d307931…`), lock trỏ lại, `models_0` ghi lại. Giá: khung nghiêng 90° rớt xuống 0,121, một
tư thế recognition cũng không khớp được.

**Quy tắc rút ra, ghi vào KẾ HOẠCH §3 lớp 2**: phép căn chỉ hợp lệ khi bộ căn có **đủ hai lớp qua
cổng của firmware**, phía giả phải có đòn khó nhất định chống (giấy). Chưa có khung OV5640 nào của
tiền, ảnh in, thẻ; có ~10 khung ấy thì cả bộ căn lẫn bộ đo mới nói được về giấy bằng số, không bằng
thử trực tiếp.

## 44. Điểm sống của mặt thật dao động theo khung — luật `kSpoofTries`, 23/10

### 44.1 Triệu chứng trên kiosk

Log console của kiosk bench ngày 23/10, một lần boot (12:06–12:51), file idf.py tự ghi
`firmware/build_bench/log/idf_py_stdout_output_142190`. Một nhân viên (id 6) chấm nhiều lượt, có lượt
đứng gần, có lượt ở mép. "Vùng cắt đạt" là `min(2,7, 320 / cạnh mặt)` theo `fitted()` của
`preproc.cpp`, với cạnh mặt là cạnh dài của hộp:

| Phán quyết | Số lần | Cạnh mặt | Vùng cắt đạt | live |
|---|---:|---|---|---|
| `MATCH`, mặt xa | 3 | 104–126 px | 2,54–2,7× | 0,811–0,981 |
| `MATCH`, mặt gần | 6 | 187–206 px | 1,55–1,71× | 0,589–0,957 |
| `SPOOF` | 4 | 190–209 px | 1,53–1,68× | 0,023–0,424 |

Bốn khung `SPOOF` gom thành ba lượt đứng, một lượt trượt hai lần liền. Lượt nào cũng có lần thử kế
tiếp qua ngưỡng và khớp, chậm nhất 1,12 s sau khung dưới ngưỡng đầu tiên. Dòng verdict lúc ấy không
ghi vị trí mặt, nên không đếm được khung nào ở góc.

### 44.2 Thử giả thuyết "thiếu ngữ cảnh" trên 87 khung

Chấm bằng file đang trên `models.lock.json`: `minifasnet_s8.espdl`, sha `ed94406b…`, tức hàng
`int16_top1` của run `20260918-0118_c1d09c8_5d7b35`, mô phỏng bằng executor của ESP-PPQ. Crop đi
đúng đường board (`fitted_square` + `resample_square` của `postproc/preproc.py`), hộp mặt lấy từ
`antispoof.detector`, trên 87 khung có mặt của `test_device` (62 thật, 25 giả). Đây là phép thăm dò
một lần ở scratchpad, không có target.

Crop như board cắt hôm nay: mặt thật 59/62 ≥ 0,5, ba khung thấp nhất là `s20260911d_033` 0,196,
`s20260911a_008` 0,281 và `s20260911d_030` 0,486, cả ba đều có vùng cắt ≥ 2,09×. Khung giả 25/25
dưới ngưỡng, cao nhất **0,010**.

Cắt lại chính các khung thật ấy với vùng nhỏ dần, đặt giữa mặt. Có 17 khung đủ chỗ để vùng 2,0×
nằm trọn trong ảnh:

| Vùng cắt | dưới 0,5 | median |
|---|---:|---:|
| 2,0× | 1/17 | 0,955 |
| 1,8× | 1/17 | 0,986 |
| 1,6× | 1/17 | 0,976 |
| 1,4× | 2/17 | 0,962 |
| 1,2× | 6/17 | 0,622 |

Đẩy mặt lệch tâm 0,3 cạnh vùng ở 1,6× (28 khung) đổi median −0,006, khung tệ nhất −0,538.

Trong dải 1,6–2,0× kiosk gặp, thiếu ngữ cảnh hay lệch tâm không giải thích được bốn khung
0,023–0,424. Nhưng bộ 87 khung không có mặt thật nào trên ~198 px, nên chưa loại hẳn được mặt rất
gần. Thứ đo được chắc chắn là điểm của cùng một mặt thật nhảy từ 0,023 lên 0,877 trong chưa đầy một
giây.

### 44.3 Quyết định

`kSpoofTries` = 3 (KẾ HOẠCH §4.5.5d). Trong lượt chấm công, liveness dưới `live_min` chưa tới lần
thứ ba không phải phán quyết; pipeline thử lại theo nhịp `kRetryDetects` và log từng lần trượt kèm vị
trí mặt. Áp vào log 44.1, cả ba lượt đều không còn hiện "giả". Mức an ninh không đổi: sau một `SPOOF`
pipeline vẫn thử lại cùng nhịp ấy, lần qua vẫn chỉ cần một khung trên ngưỡng, và phía giả của 44.2
đứng dưới 0,010. Không đổi: `live_min` 500‰, crop 2,7×, các cổng hình học. Còn mở: khung raw có nhãn
của mặt thật ≥ 200 px và ở mép, để biết vùng cắt dưới 1,6× có phải nguyên nhân phụ hay không (E8-T12).

## 45. Quét đợt bốn: SDK, kho model của hãng, bài báo và cuộc thi, bản mới sau 18/09 — 26/10

Cùng mục đích với §43: tìm model có trọng số công khai, nhìn một khung RGB, vừa board, và chưa có
trong §41.9 hay §43. Ngân sách hôm nay chặt hơn §43, tính trên bộ khoá 14/10 (`latency.md` §14.19):

| Ràng buộc | Giới hạn | Từ đâu |
|---|---|---|
| Thời gian chạy | ~83 ms | 360 ms một mặt trừ 276,7 ms của detect và recog |
| Phép tính | ~50 MMAC | V1SE 42,7 MMAC chạy 72,6 ms |
| Flash | ~765 KB | `models_0` 2.304 KB, detect + recog đã chiếm 1.538,7 KB |
| PSRAM | ~1,07 MB | PSRAM trống của kiosk 1.788 KB, đã dưới mốc 2.000 KB của E9-T31 (`ram.md` §13) |

Số tham số và MAC được đếm tĩnh: trên file ONNX/TFLite tải về, hoặc trên kiến trúc dựng lại từ code
công bố khi trọng số là pickle. Không file pickle nào được mở. Chưa có model nào chấm trên 87 khung
hay chạy trên board 🔬.

### 45.1 Lọt hoặc gần lọt ngân sách

| Model | Nguồn · ngày | Tham số · MAC | Đầu vào | Train trên | File · giấy phép |
|---|---|---|---|---|---|
| **MTFace ShuffleNetV2-0.5x** | Meituan, đội hạng 1 CVPR 2024 (arXiv 2404.08450), `Xianhua-He/cvpr2024-face-anti-spoofing-challenge`, 24/09/2024 | 0,24M · 34,6 MMAC ở 224, 17,7 ở 160, 11,3 ở 128; đếm trên kiến trúc dựng lại | **cả khung hình**, resize 224×224, mean/std ImageNet | ~30 triệu ảnh riêng, chỉ tấn công vật lý (issue #8, #12 của repo) | pickle `.pth` 3,17 MB, có `export.py` ra ONNX · code MIT, trọng số chưa ghi |
| SmartFace `R7_SC_FULL_crop15` | `anh1303/SmartFace-AIoT-Based-Staff-Management-Attendance-System`, 07/10/2026 | 0,43M · 40,7 MMAC ở 80×80; đếm trên ONNX | 80×80 BGR [0,1], crop 1,5× | CelebA-Spoof đủ, thêm augment làm yếu dải tần FFT | ONNX 1,74 MB · không có LICENSE |
| FeatherNetB RGB | `dtruong46me`, Kaggle, 24/06/2024 | 0,34M · 80,2 MMAC ở 224, 40,9 ở 160 | 224, không chuẩn hoá | LCC-FASD | pickle `.ckpt` 4,48 MB · MIT |
| NXP MPP `antispoofing.tflite` | `nxp-mcuxpresso/mcux-sdk-middleware-mpp`, 09/06/2026 | 15,1K · 6,93 MMAC; đếm trên TFLite | **ảnh xám** 96×96, crop 1,0× | không ghi; app của NXP cho nó luồng IR | TFLite INT8 · README cấm dùng để train hay dựng model phái sinh |

- **MTFace** là model duy nhất vừa ngân sách mà không chỉ train trên CelebA-Spoof. Repo không có số
  nào cho bản 0.5x; số công bố là của ResNet-50 trên UniAttackData (ACER P1 0,20). Channel shuffle
  xuất ra `Reshape`/`Transpose`/`Gather`, cả ba có trong esp-dl 3.3.11. Biến thể kiến trúc suy từ
  code và cỡ file, chưa đọc được `state_dict`.
- **SmartFace R7** là MiniFASNetV2 không SE, cùng bộ op với bản đang nạp, và cả 120 tensor khác bản
  gốc. Tác giả tự báo LCC-FASD AUC 0,840, ACER chéo bộ ~27%. Nó chỉ train trên CelebA-Spoof, tức
  đúng nhóm đã hỏng trên OV5640 ở §41.9.
- **FeatherNetB** gần lọt: muốn vừa thời gian phải xuống 160 và train lại. Tác giả báo ACER 16,39%
  trên LCC dev.
- **NXP** không dùng được: ảnh xám, nhiều khả năng học trên IR, và giấy phép cấm làm model phái sinh.

### 45.2 Vượt ngân sách, chỉ đáng làm teacher

- MTFace ResNet-50 và Swin-V2 train trên cùng ~30 triệu ảnh. Đây là teacher có dữ liệu rộng nhất từng
  tìm được cho đường distill của ADR-0003.
- SDA-FAS (ECCV 2022, MIT; HTER OCI→M 5,00, ICM→O 5,07), IADG (CVPR 2023, Apache-2.0), GAC-FAS (CVPR
  2024, ResNet-18), DGUA-FAS (ICIP 2023, MobileViT-S, có attention).

### 45.3 Loại

| Lý do | Model |
|---|---|
| Quá cỡ | SeetaFace6 `fas_first` (ResNet-18, 11,2M · 1,83 GMAC) và `fas_second` (SSD, 2,38M · 553 MMAC); Sophgo `cls_rgbliveness` (~11 MB INT8); Horizon X2 `faceAntiSpfRGB` (3,49M · 153 MMAC, op riêng); facenox AuraFAS (1,23M · 486,5 MMAC, AGPL); MobileNetV3-Small 2026 của SmartFace E1, kkirtac, spoofnet-v1, MTFace (1,1–1,5M); SATS-X (1,73M); huyquangthai (5,7M); MTFace ShuffleNetV2-1.0x (1,24M) |
| Chỉ có bản đã biên dịch | Kendryte K230 `face_liveness_rgb.kmodel` (723 KB, không công bố kiến trúc); Sophgo `.cvimodel` |
| Sai bài toán | vinaybr temporal INT8 (10 khung + cảm biến, LSTM); josephgitau (phát hiện face-swap); SmartFace E2 (DCT 224² trên CPU, ACER 25% ngay trong miền) |
| MiniFASNet đóng gói lại | InspireFace Silent Liveness (MiniVision, crop 2,7×); Seeed reCamera; uniface; `thai231004` (121/121 tensor trùng MiniFASNetV2); HeronKyaw; vishalsgithub; các repo MOSIP Decode |
| Không có model RGB chống giả | ESP-DL v3.3.14 và ESP-WHO, NXP eIQ, STM32 zoo, Hailo, Vitis AI 3.5, rknn_model_zoo, TI, Arm, GreenWaves, Himax/SSCMA, PaddleX/PaddleClas/PaddleHub, MindSpore/Ascend, ncnn/MNN/TNN/Tengine, MaixHub (1.287 model), Edge Impulse, Qualcomm AI Hub (FaceAttribNet chỉ ra vector `liveness_feature`), Kneron (chỉ có mã), OpenCV zoo, Luxonis |
| Không phát hành trọng số | SSDG, SSAN, SAFAS, NAS-FAS, Tiny-FASNet (ảnh depth), CENATAV, kprokofi `MN3_small_075`, CDCN và DC-CDN chính thức |

### 45.4 Đọc ra

- Martinez-Díaz (CVPRW 2023) train ShuffleNet, MobileNetV3 và MicroNet trên CelebA-Spoof rồi chấm
  WFAS: HTER 36–44%, ngang ResNet-50 (44,5). Cùng kết luận với §41.9: CelebA-Spoof là nguồn của vấn
  đề, không phải kiến trúc.
- Trong cỡ board chỉ còn MTFace ShuffleNetV2-0.5x là ứng viên chưa chấm có dữ liệu train không thuần
  CelebA. Nó nhìn cả khung hình, trong khi §41.2 cho thấy tín hiệu nằm ở vành ngữ cảnh quanh mặt.
  Phải chấm cả hai cách cắt trên 87 khung trước khi tính tới firmware.
- Trọng số của MTFace và FeatherNetB là pickle, nên chỉ mở bằng `torch.load(weights_only=True)`.

### 45.5 Thăm dò MTFace ShuffleNetV2-0.5x — float, 26/10

Đây là phép thăm dò một lần ở scratchpad, không có target (như §44.2).
- **Trọng số:** `shufflenetv2_0.5x.pth` (3.166.457 B, sha `bfcac00693fd2bf1…`), mở bằng
  `torch.load(weights_only=True)`. File ghi `arch` `shufflenetv2_0.5x`, epoch 50; `state_dict_ema` rỗng
  nên dùng `state_dict`.
- **Kiến trúc:** dựng lại theo `nets/shufflenetv2.py` của repo, nạp `strict` khớp đủ khoá.
- **Tiền xử lý:** như `export.py` của họ: RGB 224×224, chia 255, mean/std của ImageNet. Điểm sống là
  lớp 0 của softmax.

**87 khung board** (62 thật, 25 giả). Crop đi đường board (`fitted_square` + `resample_square` lên
224), hộp mặt lấy từ `antispoof.detector`:

| Cách cắt | AUC | thật ≥ 0,5 | giả < 0,5 | thật mất khi chặn hết giả | p5 thật − p95 giả | thật min · giả max |
|---|---:|---:|---:|---:|---:|---|
| cả khung 480×320 | 0,9994 | 16/62 | 25/25 | 1/62 | +0,014 | 0,003 · 0,004 |
| 4,0× | 0,9800 | 28/62 | 25/25 | 12/62 | −0,003 | 0,003 · 0,074 |
| **2,7×** (firmware) | **0,9813** | 28/62 | 25/25 | **11/62** | −0,003 | 0,003 · 0,074 |
| 2,0× | 0,9652 | 27/62 | 25/25 | 21/62 | −0,006 | 0,002 · 0,074 |
| 1,5× | 0,9335 | 9/62 | 25/25 | 30/62 | −0,036 | 0,000 · 0,085 |
| V1SE INT8, 2,7× (§43.4) | 1,0000 | 59/62 (§44.2) | 25/25 | **0/62** | +0,559 | 0,073 · 0,003 |

Chia theo phiên chụp:

| Phiên | Cả khung, median | 2,7×, median |
|---|---:|---:|
| `s20260911d`, 36 khung thật trong phòng tối (recognition §7) | 0,129 | 0,209 |
| `p2that`, 4 khung thật | 0,448 | 0,986 |
| `p2gia`, 4 khung giả cùng phiên với `p2that` | 0,001 | 0,000 |

- Cả khung tách gần hết theo thứ hạng nhưng điểm bị sập: 46/62 mặt thật dưới 0,5. Muốn giữ 61/62 phải hạ
  ngưỡng xuống khoảng 0,005.
- Cả 25 khung giả của bộ đều kề ống kính (§43.1). Ở chế độ cả khung, model có thể chỉ đang thấy "màn hình
  choán khung", chứ không thấy mặt giả.

**`phone_eval`** (76 thật, 35 giả, ảnh chụp bằng điện thoại):
- Mọi ảnh đều dưới 0,5.
- AUC 0,063 ở cả khung và 0,308 ở 2,7×, tức **đảo chiều**: đòn giả được chấm "sống" hơn mặt thật.
- Trên cùng bộ, V1SE INT8 ở §43.5 cho `live_xa` 19/20 và `attack_anh` 12/12.

**Tập lớn**, view wide 2,7× của shard (lưu sẵn ở 224). AUC của SynthASpoof và Axon chấm từng đòn với
phần thật của chính bộ ấy (bonafide 2.000, selfie 24):

| Tập | MTFace AUC | V1SE AUC (§43.5, T · I) | MTFace: thật ≥ 0,5 · giả < 0,5 | V1SE I: thật · giả (§43.5) |
|---|---:|---:|---|---|
| NUAA | 0,9926 | 0,9999 · 0,9999 | 0,929 · 0,975 | 0,895 · 0,999 |
| LCC eval | **0,8807** | 0,856 · 0,853 | 0,675 · 0,887 | 0,901 · 0,558 |
| SynthASpoof in | 0,9020 | — | 0,453 · 0,987 | 0,812 · 0,970 |
| SynthASpoof iPad | 0,7586 | — | 0,453 · 0,870 | 0,812 · 0,515 |
| SynthASpoof Samsung | 0,9149 | — | 0,453 · 0,970 | 0,812 · 0,865 |
| SynthASpoof webcam | 0,8394 | — | 0,453 · 0,938 | 0,812 · 0,938 |
| `unique` phát lại | 0,9354 | — | 0,692 · 0,980 | 1,000 · 0,823 |
| Axon giấy 3D | 0,9698 | — | 0,875 · 0,896 | 1,000 · 0,306 |
| Axon cutout | 0,9444 | — | 0,875 · 0,842 | 1,000 · 0,692 |
| Axon latex · silicone · vải 3D | 0,726 · 0,619 · 0,680 | — | 0,875 · 0,18 / 0,13 / 0,22 | 1,000 · 0,06 / 0,02 / 0,14 |

**Đọc ra:**
- **Điểm vận hành:** ở ngưỡng 0,5 của chính nó, MTFace nghiêng hẳn về phía "giả". Nó chặn nhiều đòn hơn
  V1SE ở mọi tập lớn, nhưng loại oan nhiều mặt thật hơn (SynthASpoof bonafide 0,453 so với 0,812).
- **Khả năng phân biệt:** AUC không phụ thuộc ngưỡng. MTFace chỉ nhỉnh hơn ở LCC (0,881 so với
  0,853–0,876) và kém hơn ở NUAA.
- **Miền camera:** kém rõ. Ở crop 2,7× của firmware, chặn hết giả thì mất 11/62 mặt thật (V1SE mất 0/62).
  Trên ảnh điện thoại thì đảo chiều.
- **Kết luận:** dữ liệu riêng 30 triệu ảnh không cứu được khi đổi camera, nên model này không thay được
  V1SE và không đáng nhập thành run.

## 46. Ảnh thẻ in trên OV5640: model cho qua 18/41 khung, độ nét bề mặt tách được — 06/12

### 46.1 Cách thu

Chủ repo báo một tấm ảnh thẻ in giơ trước kiosk không bị gọi là giả. Board chạy
`drv_camera/test_apps/sensor`, ca `metered frames reach the host as raw rgb565`; host kéo về bằng
`make board-frames SESSION=<phiên> SPOOF=anh_the`, sau `make board-save` và trước `make board-restore`.

| Phiên | Khung | Thấy mặt | Cạnh dài hộp mặt | gain16 | Vật trước ống kính |
|---|---:|---:|---|---|---|
| `anhthe0612` | 24 | 24 | 81–152 px | 29–41 | một tấm ảnh thẻ in giấy bóng, cầm tay, giữ gần một chỗ |
| `anhthe0612b` | 18 | 17 | 78–152 px | 25–48 | cùng tấm ảnh, đổi vị trí và khoảng cách giữa các khung |

Nhãn kiểm bằng mắt trên cả 42 khung: khung nào cũng là tấm ảnh in với ngón tay giữ ở mép, và một đốm
LED xanh phản chiếu trên mặt giấy. Một người, một phòng, một buổi tối, phơi sáng 868 dòng. Hai phiên
chưa nằm trong split nào; `test_device` v1 giữ nguyên 62 khung thật và 25 khung màn hình.

### 46.2 File INT8 trên lock

Chấm như §44.2: `minifasnet_s8.espdl` sha `ed94406b…`, hàng `int16_top1` của run
`20260918-0118_c1d09c8_5d7b35`, executor của ESP-PPQ, crop 2,7× qua `fitted_square` + `resample_square`,
hộp mặt từ `antispoof.detector`, sàn 0,5. "Qua cổng kiosk" là cạnh dài hộp mặt từ 100 px và ô vuông
1,0× nằm trọn khung (KẾ HOẠCH §4.5.5d). Phép thăm dò một lần ở scratchpad, không có target.

| Tập | Thấy mặt | Điểm sống | Đạt 0,5 | Qua cổng kiosk | Qua cổng và đạt 0,5 |
|---|---:|---|---:|---:|---:|
| `anhthe0612` | 24 | 0,031–0,994 | 12 | 21 | 11 |
| `anhthe0612b` | 17 | 0,000–0,957 | 6 | 5 | 0 |
| Ảnh in, cả hai | 41 | 0,000–0,994 | **18** | 26 | **11** |
| Mặt thật `test_device` | 62 | — | 59 | 48 | 46 |
| Màn hình `test_device` | 25 | ≤ 0,010 | 0 | 3 | 0 |

Điểm của cùng một tấm ảnh đi theo tư thế giơ chứ không theo khung: năm khung đầu của `anhthe0612` giữ
gần một chỗ chấm 0,814–0,994, tám khung cuối dịch ảnh lên mép trên chấm 0,031–0,152. Kiosk cấp quyền
khi một khung đạt sàn và khớp mặt, nên người giơ ảnh chỉ cần gặp một tư thế như năm khung đầu.

### 46.3 Độ nét bề mặt

Đại lượng ở §3 của `nghien-cuu-chong-gia-mao-ov5640.md`, tính lại theo đúng phép `preproc.cpp` chạy: ô vuông 1,0× của hộp
mặt, lưới 81×81 trung bình vùng, độ chói `77·R + 150·G + 29·B`, trung bình trị tuyệt đối Laplace bốn
lân cận trên 79×79 ô trong, chia độ lệch chuẩn của độ chói trên cả lưới
(`postproc/preproc.py` `face_surface`). Bản trọng số nguyên lệch bản 0,299/0,587/0,114 của file nghiên
cứu trong ±0,11% trên 128 khung. Số của file nghiên cứu thấp hơn 1,054 lần vì hồi đó ô mặt đi qua một
bộ lấy mẫu khác; ngưỡng phần dư −0,062 của nó vì thế không đem sang được.

| Nhóm | Khung | thấp nhất | p5 | trung vị | p95 | cao nhất |
|---|---:|---:|---:|---:|---:|---:|
| Mặt thật | 62 | 0,111 | 0,133 | 0,177 | 0,220 | 0,251 |
| Màn hình | 25 | 0,088 | 0,091 | 0,107 | 0,136 | 0,144 |
| Ảnh thẻ in | 41 | 0,071 | 0,091 | 0,101 | 0,115 | 0,126 |

AUC của riêng độ nét: thật–in **0,9972**, thật–màn hình 0,9852. AUC của điểm sống: thật–in 0,8761,
thật–màn hình 1,0000.

Ba phép kiểm nhiễu:
- **Cỡ mặt.** Độ nét của ảnh in không đổi theo bề rộng mặt (hệ số tương quan +0,12; trung bình
  0,098–0,105 ở bốn dải bề rộng 60–120 px). 57 khung mặt thật có bề rộng không quá 116 px đứng ở
  trung vị 0,176.
- **Gain.** Ảnh in chụp ở gain16 25–48, mặt thật ở 35–64 (trung vị 64). Trên mặt thật, tương quan
  gain–độ nét là +0,10; bảy khung mặt thật có gain trong dải của ảnh in (`live1309`, 35–45) đứng ở
  0,151–0,219, trung vị 0,154, vẫn trên mọi khung ảnh in. Trong ảnh in, tương quan gain–độ nét là −0,43.
- **Phần dư trừ xu hướng cỡ mặt** ở §3.4 của `nghien-cuu-chong-gia-mao-ov5640.md` không dùng được cho ảnh in: mặt in nhỏ nên
  đường xu hướng kéo ngưỡng xuống theo, và nó chỉ đặt 13/41 khung dưới −0,062.

Khung mặt thật thấp nhất, `s20260911d_045` (0,111), là một khung quay đầu bị nhoè, mặt cắt ở mép trên;
nó không qua cổng ô vuông. Kế đó là 0,128.

### 46.4 Ghép hai sàn

Một khung qua khi `live ≥ 0,5` và `độ nét ≥ sàn`:

| Sàn độ nét | Thật giữ | Thật qua cổng kiosk | In lọt | In qua cổng lọt | Màn hình lọt |
|---|---:|---:|---:|---:|---:|
| không có | 59/62 | 46/48 | 18/41 | 11/26 | 0/25 |
| 0,110 | 59/62 | 46/48 | 3/41 | 2/26 | 0/25 |
| 0,115 | 58/62 | 46/48 | 1/41 | 1/26 | 0/25 |
| 0,120 | 58/62 | 46/48 | 0/41 | 0/26 | 0/25 |
| **0,125** | 58/62 | 46/48 | **0/41** | **0/26** | 0/25 |
| 0,130 | 57/62 | 45/48 | 0/41 | 0/26 | 0/25 |
| 0,140 | 53/62 | 42/48 | 0/41 | 0/26 | 0/25 |

Hai dấu hiệu không trùng chỗ hở: riêng độ nét ở 0,125 để lọt 4/25 khung màn hình (0,130–0,144) và 1/41
khung ảnh in (0,126), cả năm đều bị model chặn; 18 khung ảnh in model cho qua có độ nét 0,091–0,115.

### 46.5 Sàn thử đầu: 125‰ trên mẫu số độ lệch chuẩn

Sàn thử đầu là 125‰, đứng cách khung ảnh in cao nhất mà model cho qua 0,010 và cách khung mặt thật
thấp nhất qua cổng kiosk 0,003. 46.6 là phép thử nó trên kiosk; 46.7 và 46.8 thay nó.

### 46.6 Thử trên kiosk: 5 trong 73 khung vẫn lọt

Bản `bench` có cổng độ nét (mẫu số độ lệch chuẩn, sàn 125‰) chạy trên kiosk, chủ repo thử mặt thật
và tấm ảnh thẻ trong một lần boot, log console 10 phút. Mỗi lần `verify()` ghi điểm sống và độ nét
đo trên chip. Trong 112 khung được chấm, 76 khung có điểm sống từ 0,5:

| Nhóm khung, điểm sống ≥ 0,5 | Khung | Độ nét trên chip | Cạnh mặt | Điểm khớp |
|---|---:|---|---|---|
| Bị sàn độ nét chặn | 68 | 0,077–0,122 | — | — |
| Qua, khớp nhân viên 6 | 3 | 0,170–0,177 | 79×101 tới 135×182 px | 0,515–0,722 |
| Qua, khớp nhân viên 6 | 5 | 0,130–0,134 | 76×101 tới 81×108 px | 0,476–0,543 |

Chủ repo không gán nhãn từng lượt, chỉ báo tấm ảnh in **vẫn được nhận ở vài góc**. Năm khung của hàng
cuối mang đúng dấu của tấm ảnh ở 46.2 (mặt nhỏ sát cổng 100 px, điểm khớp thấp), một trong số đó đến
ngay sau hai lần trượt 0,101 và 0,096 ở cùng vị trí, nhưng log không tự chứng minh đó là tấm ảnh. 36
khung còn lại có điểm sống dưới 0,5, độ nét 0,072–0,172.

Độ nét đo trên chip khớp bản host về mức: nhóm bị chặn quanh 0,09–0,10 như trung vị 0,101 của ảnh in
ở 46.3, nhóm khớp điểm cao quanh 0,17 như trung vị 0,177 của mặt thật. Thứ không khớp là đuôi: ở nhịp
vài khung mỗi giây, tấm ảnh chạm 0,13 ở những tư thế mà 41 khung của 46.1 không có.

### 46.7 Đổi mẫu số: độ chói trung bình thay độ lệch chuẩn

Mở ô mặt 81×81 của các khung sát biên ra nhìn: ô của ảnh in nhạt và mờ đều, ô của mặt thật tương phản
mạnh. Chia cho độ lệch chuẩn là chia đi đúng chỗ khác nhau ấy. Năm đại lượng trên cùng lưới 81×81,
cùng 128 khung, độ chói thang 0–255:

| Đại lượng | Thật: thấp nhất · p5 · trung vị | In: trung vị · p95 · cao nhất | Thật qua cổng thấp nhất ÷ in cao nhất |
|---|---|---|---:|
| trung bình \|Laplace\| ÷ độ lệch chuẩn (46.3) | 0,111 · 0,133 · 0,177 | 0,101 · 0,115 · 0,126 | 1,01 |
| trung bình \|Laplace\| | 6,43 · 6,56 · 9,53 | 2,85 · 3,27 · 3,65 | 2,09 |
| trung bình \|Laplace\| ÷ trung bình độ chói | 0,071 · 0,076 · 0,111 | 0,026 · 0,032 · 0,034 | **2,12** |
| độ lệch chuẩn độ chói | 34,8 · 41,6 · 53,8 | 28,1 · 33,2 · 33,5 | 1,04 |
| độ lệch chuẩn ÷ trung bình | 0,381 · 0,496 · 0,624 | 0,266 · 0,303 · 0,309 | 1,23 |

Lượng chi tiết tuyệt đối của ảnh in chỉ bằng ba phần mười của mặt thật; độ lệch chuẩn của nó cũng thấp
hơn, nên thương của hai thứ ấy kéo hai nhóm lại gần nhau. Chia cho trung bình độ chói giữ được tính
không đổi theo phơi sáng và gain mà không chia mất độ tương phản. Cùng đại lượng ấy trên lưới thô hơn
cho tỉ số 2,32 (54×54), 2,23 (41×41) và 2,04 (27×27); lưới 81×81 giữ nguyên.

Số của đại lượng mới, tính bằng `face_surface` của `postproc/preproc.py` (số nguyên tới phép chia
cuối, như `preproc.cpp`):

| Nhóm | Khung | thấp nhất | p5 | trung vị | p95 | cao nhất |
|---|---:|---:|---:|---:|---:|---:|
| Mặt thật | 62 | 0,0710 | 0,0761 | 0,1112 | 0,1683 | 0,2077 |
| Màn hình | 25 | 0,0421 | 0,0429 | 0,0514 | 0,0584 | 0,0664 |
| Ảnh thẻ in | 41 | 0,0148 | 0,0219 | 0,0264 | 0,0323 | 0,0342 |

AUC của riêng độ nét: thật–in 1,0000, thật–màn hình 1,0000. Theo phiên của mặt thật:

| Phiên | Khung | gain16 | thấp nhất · trung vị · cao nhất |
|---|---:|---|---|
| `live1309` | 7 | 35–45 | 0,0710 · 0,0770 · 0,0834 |
| `p2that` | 4 | 56–60 | 0,1075 · 0,1084 · 0,1120 |
| `s20260911a` | 11 | 54–64 | 0,0863 · 0,1144 · 0,1426 |
| `s20260911b` | 2 | 64 | 0,1343 · 0,1442 · 0,1541 |
| `s20260911c` | 2 | 64 | 0,1487 · 0,1782 · 0,2077 |
| `s20260911d` | 36 | 60–64 | 0,0726 · 0,1214 · 0,1900 |

Trên mặt thật, tương quan gain–độ nét là +0,50: phiên sáng nhất đứng thấp nhất. Trên ảnh in, tương quan
với gain là −0,47 và với bề rộng mặt là +0,42.

Ghép với `live ≥ 0,5`, mọi sàn từ 0,035 tới 0,070 cho cùng một kết quả:

| Sàn độ nét | Thật giữ | Thật qua cổng kiosk | In lọt | In qua cổng lọt | Màn hình lọt | Riêng độ nét: màn hình lọt |
|---|---:|---:|---:|---:|---:|---:|
| không có | 59/62 | 46/48 | 18/41 | 11/26 | 0/25 | — |
| 0,035 | 59/62 | 46/48 | 0/41 | 0/26 | 0/25 | 25/25 |
| **0,050** | 59/62 | 46/48 | **0/41** | **0/26** | 0/25 | 16/25 |
| 0,070 | 59/62 | 46/48 | 0/41 | 0/26 | 0/25 | 0/25 |

### 46.8 Sàn thứ hai: 50‰ trên mẫu số trung bình

Độ nét bề mặt là trung bình trị tuyệt đối Laplace chia **trung bình độ chói**, sàn `surface_min`
**50‰** (KẾ HOẠCH §3 "Cổng độ nét bề mặt", §4.5.5d; ADR-0007). Sàn đứng giữa ảnh in cao nhất (0,0342)
và mặt thật thấp nhất (0,0710) theo tỉ lệ, cách mỗi phía khoảng 1,4 lần. Năm khung lọt ở 46.6 không có
ảnh thô để tính lại; nếu độ lệch chuẩn trên trung bình của chúng nằm trong dải của ảnh in (tới 0,309)
thì 0,134 của đại lượng cũ ứng với không quá 0,041 của đại lượng mới.

Còn mở, đều thuộc E8-T12: 🔬 chưa thử lại trên kiosk bằng chính tấm ảnh ấy; 🔬 phòng rất tối, nơi nhiễu
cảm biến cộng vào tử số; 🔬 mặt thật dưới ánh sáng mạnh hơn phiên `live1309`; 🔬 một tấm ảnh in khác và
ảnh in to bằng mặt thật giơ ở cự ly đứng chấm; 🔬 sàn chọn trên chính 128 khung này, chưa có tập giữ
riêng; 🔬 hộp mặt ở đây do checkpoint float của detector cho, trên chip là file INT8.

### 46.9 Thử lại trên kiosk, và sàn 45‰

Bản `bench` với mẫu số trung bình và sàn 50‰ chạy trên kiosk; chủ repo thử lại trong cùng phòng, cùng
buổi tối, rồi báo mặt thật được chấm và ảnh giả bị loại, không gán nhãn từng lượt. Log của lần thử có
34 khung được chấm trong 26 giây:

| Nhóm khung | Khung | Điểm sống | Độ nét trên chip | Hộp mặt |
|---|---:|---|---|---|
| Khớp nhân viên 6 | 3 | 0,990–1,000 | 0,087 · 0,062 · 0,059 | 108×152 · 146×200 · 165×223 px |
| Bị từ chối, điểm sống ≥ 0,5 | 24 | 0,651–1,000 | 0,023–0,038, trung vị 0,030 | 74×101 tới 129×168 px |
| Bị từ chối, điểm sống dưới 0,5 | 7 | — | 0,021–0,033 | — |

Không khung nào đạt cả hai sàn mà không khớp một mẫu của nhân viên 6 ở điểm 0,489–0,749; `SPOOF` phát
19 lần. Nhóm bị từ chối đứng đúng dải của ảnh in ở 46.7 (trung vị 0,026, cao nhất 0,034), nhỉnh hơn ở
đỉnh: 0,038.

Ba khung khớp thấp hơn mọi khung mặt thật của 46.7 (thấp nhất 0,071): hai lượt đứng sát, hộp mặt cao
200 và 223 px, đo 0,062 và 0,059. Trong 62 khung mặt thật của 46.7, hộp cao nhất là 197 px và tương
quan giữa cạnh mặt với độ nét là −0,19.

Gộp cả host lẫn kiosk, ảnh in cao nhất là 0,038 và mặt thật thấp nhất là 0,059. Sàn `surface_min` hạ
xuống **45‰**: cách phía ảnh in 1,18 lần và phía mặt thật 1,31 lần (KẾ HOẠCH §3 "Cổng độ nét bề mặt",
§4.5.5d; ADR-0007). Phần rộng hơn dành cho mặt thật, vì độ nét giảm theo gain (46.7) nên dưới ánh sáng
mạnh cả hai phía cùng đọc thấp xuống. Với sàn 45‰, 34 khung của lần thử này và 128 khung của 46.7 cho
đúng kết quả đã ghi ở sàn 50‰.

Còn mở, đều thuộc E8-T12: 🔬 mặt thật đứng sát dưới ánh sáng mạnh; 🔬 phòng rất tối, nơi nhiễu cảm biến
cộng vào tử số của ảnh in; 🔬 một tấm ảnh in khác và ảnh in to bằng mặt thật giơ ở cự ly đứng chấm; 🔬
sàn chọn trên chính các khung này, chưa có tập giữ riêng; 🔬 lần thử trên kiosk không có nhãn từng lượt.

### 46.10 Tờ tiền qua cả hai sàn, và cảm biến khoảng cách không thấy vật giơ sát

Sau khi sàn 45‰ lên kiosk, chủ repo giơ một tờ tiền polymer gập lại còn phần chân dung và báo nó vượt
bước chống giả. Chân dung ấy không khớp nhân viên nào (điểm khớp cao nhất 0,124), nên máy báo không
nhận ra chứ không mở cửa; thứ đo ở đây là bước chống giả.

**Trên kiosk**, 45 giây log của bản `bench`: 74 phán quyết, điểm sống 0,932–0,998.

| Phán quyết | Số lần | Độ nét trên chip |
|---|---:|---|
| `UNKNOWN`, tức đã qua cả hai sàn | 49 | 0,045–0,052 |
| `SPOOF`, dưới sàn độ nét | 25 | 0,039–0,045 |

**Khung thô**, phiên `anh2_0612` thu như 46.1 (`SPOOF=anh_in_2`): 15 khung, 13 khung thấy mặt, hộp mặt
75×102 tới 109×151 px, gain16 23–33. Nhãn kiểm bằng mắt: khung nào cũng là tờ tiền cầm tay. File INT8
trên lock chấm 12/13 khung từ 0,5 trở lên (0,261–0,999). Độ nét 0,0347–0,0575, trung vị 0,0449; 6 khung
từ 0,045, 5 khung từ 0,050, 3 khung từ 0,055. Chân dung trên tờ tiền là nét khắc, đậm và nhiều đường
nét hơn tấm ảnh thẻ của 46.1, nên ô mặt của nó giữ được lượng chi tiết mà ảnh thẻ mất.

**Không sàn nào tách được tờ tiền khỏi mặt thật.** Mặt thật trên kiosk đo 0,059–0,110 qua 12 lượt khớp
của 46.9 và của lần thử dưới đây; tờ tiền tới 0,052 trên kiosk và 0,0575 trên khung thô. Sàn 55‰ chặn
mọi khung tờ tiền đã thấy trên kiosk nhưng để mặt thật thấp nhất chỉ cách sàn 1,07 lần; sàn 60‰ loại
luôn hai lượt mặt thật.

**Cảm biến khoảng cách.** Một bản `bench` tạm in số đọc gần nhất của VL53L1X vào dòng phán quyết (không
commit). Chủ repo giơ lần lượt tờ tiền, ảnh thẻ, rồi đứng chấm bằng mặt thật:

| Vật trước máy | Phán quyết | Độ nét trên chip | Số đọc VL53L1X |
|---|---|---|---|
| Tờ tiền | 2 `UNKNOWN` | 0,049 · 0,051 | 65535 mm cả hai lần |
| Ảnh thẻ | 6 `SPOOF` | 0,029–0,036 | 65535 mm cả sáu lần |
| Mặt thật, hộp rộng 81–98 px | 5 `MATCH` | 0,080–0,107 | 65535 mm bốn lần, 9 mm một lần |
| Mặt thật, hộp rộng 111–212 px | 4 `MATCH` | 0,073–0,110 | 247–393 mm |

65535 mm là số của trường trống. Cảm biến không thấy tờ tiền hay tấm ảnh ở chỗ chúng qua được cổng cỡ
mặt, và cũng không thấy người đứng ở cự ly thường; nó chỉ đọc được khi người đứng sát. So cỡ mặt trên
khung với khoảng cách để suy ra kích thước thật của khuôn mặt vì thế không làm được bằng cảm biến này
ở vị trí hiện tại.

Còn mở (E9-T54): một đòn giấy nét và tương phản cao qua được cả model lẫn sàn độ nét. Hai hướng chưa
đo: 🔬 đổi độ sáng màn hình giữa hai khung rồi so độ chói của ô mặt, vì vật giơ cách ống kính vài cm
nhận ánh sáng màn hình mạnh hơn mặt người đứng xa nhiều lần; 🔬 yêu cầu quay đầu, vì góc nghiêng tính
từ năm điểm mốc không đổi khi xoay một tấm phẳng.

