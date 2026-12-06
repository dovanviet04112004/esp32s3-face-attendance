# esp32s3-face-attendance

[![firmware](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/firmware.yml/badge.svg?branch=main)](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/firmware.yml)
[![deploy](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/deploy.yml/badge.svg?branch=main)](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/deploy.yml)
[![frontend](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/frontend.yml/badge.svg?branch=main)](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/frontend.yml)
[![ml](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/ml.yml/badge.svg?branch=main)](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/ml.yml)
[![contracts](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/contracts.yml/badge.svg?branch=main)](https://github.com/dovanviet04112004/esp32s3-face-attendance/actions/workflows/contracts.yml)
[![license](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Hệ thống chấm công bằng khuôn mặt gồm hai phần: **máy chấm công** chạy trọn trên một vi điều khiển
ESP32-S3, và **Nhân Lực**, hệ quản trị nhân sự nhận lượt chấm từ máy. Phát hiện mặt, chống giả mạo
và nhận diện đều suy luận ngay trên chip, nên ảnh khuôn mặt không rời máy. Lượt chấm đi qua MQTT/TLS
lên máy chủ, thành ngày công rồi thành bảng lương; người lao động xem công, xin nghỉ và nhận phiếu
lương trên điện thoại.

**Dashboard:** [app.cckiosk.io.vn](https://app.cckiosk.io.vn) ·
**Firmware và app Android:** [Releases](https://github.com/dovanviet04112004/esp32s3-face-attendance/releases) ·
**Kiến trúc:** [KẾ HOẠCH](docs/KE_HOACH_face_attendance_esp32s3.md)

Đồ án tốt nghiệp ngành Kỹ thuật máy tính.

## Mục lục

- [Tính năng](#tính-năng)
- [Kiến trúc](#kiến-trúc)
- [Hiệu năng](#hiệu-năng)
- [Phần cứng](#phần-cứng)
- [Model](#model)
- [Cấu trúc repo](#cấu-trúc-repo)
- [Bắt đầu](#bắt-đầu)
  - [Yêu cầu](#yêu-cầu)
  - [Backend và dashboard](#backend-và-dashboard)
  - [Firmware](#firmware)
  - [Model](#model-1)
- [Kiểm thử và CI](#kiểm-thử-và-ci)
- [Triển khai](#triển-khai)
- [Giới hạn hiện tại](#giới-hạn-hiện-tại)
- [Tài liệu](#tài-liệu)
- [Đóng góp](#đóng-góp)
- [Giấy phép](#giấy-phép)

## Tính năng

- **AI trên chip.** YuNet, MiniFASNetV1SE và MobileFaceNet-ECA chạy bằng ESP-DL ngay trên
  ESP32-S3. Một lượt ba model mất 353,6 ms; máy không gửi ảnh khuôn mặt đi đâu.
- **Chống giả mạo.** Một khung phải qua hai sàn trước bước so khớp: model chặn mặt phát lại trên màn
  hình, và phép đo độ nét bề mặt của ô mặt chặn ảnh in giơ sát ống kính. Máy chỉ kết luận giả ở lần
  thử thứ ba của một lượt, nên người thật ít bị từ chối oan.
- **Không mất công khi mất mạng.** Lượt chấm ghi vào flash trước rồi mới gửi. Máy chủ chống trùng
  bằng `unique(deviceId, localId)`, nên gửi lại bao nhiêu lần cũng chỉ thành một bản ghi.
- **Ghi danh tại máy.** HR tạo nhân viên trên dashboard; khuôn mặt chụp ba mẫu tại máy, có câu nhắc
  bằng giọng nói tiếng Việt và tiếng Anh. Vector đặc trưng lưu trên máy chủ được mã hoá và không API
  đọc nào trả ra.
- **Quản lý đội máy.** Máy tự đăng ký, ADMIN duyệt. Firmware và model cập nhật qua OTA; bản mới
  không khởi động được thì máy tự lùi về bản cũ. Cửa mở được từ xa trên dashboard.
- **Nghiệp vụ nhân sự.** Ca làm, ngày công, nghỉ phép, chỉnh công, kỳ lương và phiếu lương; dashboard
  theo vai, cổng nhân viên cài được như PWA hoặc app Android, hai ngôn ngữ Việt và Anh.
- **Bảo mật và dữ liệu cá nhân.** MQTT qua TLS, JWT riêng cho từng máy, TOTP cho vai bàn giấy, sao
  lưu mã hoá; đánh giá tác động xử lý dữ liệu cá nhân theo Nghị định 13/2023/NĐ-CP.

## Kiến trúc

```
VL53L1X ─► OV5640 ─► YuNet ─► MiniFASNetV1SE ─► MobileFaceNet-ECA ─► so cosine với mẫu trên máy
có người   160×120   mặt +    thật hay giả?     vector 512-D               │
                     5 điểm                                                ▼
                                màn · loa · servo thanh chắn ◄── máy trạng thái chấm công
                                                                           │
 ┌─── ghi flash trước, gửi qua MQTT/TLS 8883 khi có mạng ──────────────────┘
 ▼
EMQX ─► NestJS API ─► PostgreSQL ─► ngày công ─► lương
        └─► dashboard Next.js và app Android, cập nhật tức thì
```

Ba nguyên tắc định hình hệ thống:

- **Máy chủ giữ danh tính, máy giữ khuôn mặt** (KẾ HOẠCH §7.5). Danh sách nhân viên đi từ máy chủ
  xuống; mẫu khuôn mặt chụp tại máy, chỉ vector đặc trưng đi lên máy chủ và được lưu mã hoá.
- **Máy tự đăng ký, máy chủ duyệt** (KẾ HOẠCH §7.3). Máy xin vé qua HTTPS, nối broker bằng vé ấy, và
  ACL theo tên đăng nhập giữ mỗi máy trong topic của chính nó (KẾ HOẠCH §7.4).
- **Một nguồn sự thật cho mỗi hợp đồng.** Payload MQTT, bộ model đang deploy và vector kiểm thử nằm
  ở [`contracts/`](contracts/README.md); firmware, backend và frontend sinh code từ đó, không khối nào
  tự định nghĩa lại.

## Hiệu năng

Thời gian suy luận trên ESP32-S3 thật, cùng bộ model đang deploy, khi máy rảnh
([`runtime_compare.md`](docs/measurements/runtime_compare.md)):

| Runtime | Phát hiện | Chống giả | Nhận diện | Cả ba nối nhau |
|---|---:|---:|---:|---:|
| ESP-DL (đang dùng) | 32,9 ms | 73,3 ms | 246,4 ms | **353,6 ms** |
| TFLite Micro + esp-nn | 232,5 ms | 780,3 ms | 2.704,3 ms | 3.717,7 ms |

ESP-DL nhanh hơn TFLite Micro 10,5 lần trên cùng bộ model. Khi preview camera đang chạy, một lượt
mất 406,2 ms. Preview đạt khoảng 14 fps ([`ram.md`](docs/measurements/ram.md)), sát trần 14,2 fps
của OV5640 ở XCLK 27 MHz (KẾ HOẠCH §2.1).

Độ chính xác của đúng các file đang chạy trên máy, chấm trên host bằng mô phỏng ESP-PPQ; mô phỏng
này khớp `model->test()` trên chip:

| Nhánh | Kết quả | Nguồn |
|---|---|---|
| Phát hiện | AP 0,9544 với mặt từ 38 px, WIDER FACE val | [`detection/quant_ladder.md`](docs/measurements/detection/quant_ladder.md) |
| Chống giả | 128 khung do chính OV5640 chụp: giữ 59/62 mặt thật, chặn 25/25 khung màn hình ở ngưỡng 500‰ và 41/41 khung ảnh thẻ in ở sàn độ nét 45‰ | [`antispoof/measurements.md`](docs/measurements/antispoof/measurements.md) |
| Nhận diện | LFW 0,9962 · CFP-FP 0,9459 · AgeDB-30 0,9623 | [`recognition/quant_ladder.md`](docs/measurements/recognition/quant_ladder.md) |

## Phần cứng

| Linh kiện | Vai trò |
|---|---|
| ESP32-S3-CAM (ESP32-S3-WROOM-1 N16R8: 16 MB flash, 8 MB PSRAM octal) | Xử lý, chạy cả ba model |
| OV5640 | Camera DVP, khung HVGA RGB565 |
| LCD ST7796S 4,0" 320×480, cảm ứng GT911 | Màn chấm công, ghi danh khuôn mặt, cài đặt |
| VL53L1X | Đo khoảng cách: có người tới gần thì máy thức |
| MAX98357A, loa 4 Ω 3 W | Câu nhắc bằng giọng nói và tiếng báo |
| SG90 | Servo gạt thanh chắn |
| PCF8574 | Mở rộng chân: reset cảm ứng, XSHUT của VL53L1X, tắt ampli |
| DS3231 | Giữ giờ khi mất mạng |

Các module cắm lên một mạch đế hai lớp. Máy dùng hai đường 5 V tách riêng, một cho logic và loa, một
cho servo, để đỉnh dòng của servo không kéo sụt nguồn ampli (KẾ HOẠCH §2.5). Sơ đồ nguyên lý và mạch
in vẽ bằng KiCad 10, sinh từ script: xem [hardware/README.md](hardware/README.md).

Chân GPIO khai ở đúng hai chỗ, KẾ HOẠCH §2 và
[`app_config.h`](firmware/components/bsp_board/include/app_config.h); đổi chân thì sửa cả hai trong
cùng một commit.

## Model

| Nhánh | Kiến trúc | Đầu vào | File `.espdl` |
|---|---|---|---:|
| Phát hiện | YuNet (`yunet_n`): hộp mặt và 5 điểm mốc để căn mặt | 160×120 | 193 KB |
| Chống giả | MiniFASNetV1SE, đọc vùng quanh mặt rộng 2,7 lần | 80×80 | 577 KB |
| Nhận diện | MobileFaceNet-ECA, ra vector 512-D | 112×112 | 1.346 KB |

- Lượng tử bằng ESP-PPQ theo thang bốn bậc
  ([ADR-0006](docs/adr/0006-hang-luong-tu-espdl.md)): INT8, riêng nhánh chống giả giữ một lớp INT16.
  Chạy bằng ESP-DL 3.3.11, trọng số chép sang PSRAM. TFLite Micro với esp-nn vẫn dựng được
  (`AI_RUNTIME_TFLM` trong Kconfig) để làm đối chứng.
- Model nằm ở hai phân vùng riêng `models_0` và `models_1`, mỗi phân vùng 2,25 MB, nên model cập
  nhật qua OTA độc lập với firmware.
- [`contracts/models.lock.json`](contracts/models.lock.json) ghi bộ đang deploy: file, sha256, run và
  ngưỡng. Script nạp model kiểm sha256 theo lock này trước khi ghi lên board.

## Cấu trúc repo

| Thư mục | Nội dung |
|---|---|
| [`contracts/`](contracts/README.md) | JSON Schema của payload MQTT, danh sách topic, model đang deploy, vector vàng; `make gen` sinh DTO TypeScript và header C |
| `ml/` | Python 3.12, gói `facepipe` quản lý bằng uv: dữ liệu, huấn luyện, lượng tử hoá, xuất và khoá model |
| `firmware/` | ESP-IDF 6.0.2, C và C++; component chia tầng `bsp_` `drv_` `sys_` `ai_` `net_` `svc_` `ui_`, 29 test app chạy trên board |
| `hardware/` | Sơ đồ nguyên lý và mạch in KiCad, sinh từ `hardware/gen/` |
| `backend/` | NestJS 12, Prisma 7, PostgreSQL 16, Redis và BullMQ, MQTT tới EMQX |
| `frontend/` | Next.js 16, React 19, Cloudflare Kumo; tiếng Việt và tiếng Anh; cài được như PWA |
| `android/` | Trusted Web Activity đưa cổng web thành app Android |
| `deploy/` | Docker Compose cho máy dev và VPS, Traefik, cấu hình EMQX, sao lưu, `deploy.sh` |
| `tools/` | Sinh code và kiểm tra tĩnh dùng chung: `gen_contracts`, `check_comments`, `check_layers`, `check_migrations`, `check_docs`… |
| `docs/` | Kế hoạch kiến trúc, backlog, ADR, số đo, báo cáo đồ án |

## Bắt đầu

### Yêu cầu

- Linux hoặc WSL2, Docker có `docker compose`
- Node.js 24, Python 3.12 với [uv](https://docs.astral.sh/uv/)
- ESP-IDF v6.0.2 nếu dựng firmware

Mọi lệnh đi qua `Makefile` ở gốc repo; `make help` liệt kê theo nhóm.

### Backend và dashboard

```bash
make be-install fe-install
cp deploy/.env.example deploy/.env          # điền mật khẩu
cp backend/.env.example backend/.env        # khớp mật khẩu với deploy/.env, đặt SEED_ADMIN_PASSWORD
cp frontend/.env.example frontend/.env.local
deploy/emqx/gen_certs.sh 127.0.0.1          # CA và chứng thư MQTTS; certs/ không vào git
make up                                     # EMQX, PostgreSQL, Redis, MinIO
make be-prisma be-migrate be-seed
make be-dev                                 # API ở http://localhost:3000, tài liệu API ở /docs
make fe-dev                                 # dashboard ở http://localhost:3001
```

- API nối broker bằng tài khoản dịch vụ `svc-ops`. Tạo tài khoản này một lần trong bảng
  `built_in_database` của EMQX qua dashboard ở http://127.0.0.1:18083, mật khẩu là
  `EMQX_OPS_PASSWORD` (KẾ HOẠCH §7.4).
- Seed tạo `admin@kiosk.local` và một tài khoản cho mỗi vai `hr`, `payroll`, `manager`, `employee`,
  `viewer` (`@kiosk.local`), cùng mật khẩu `SEED_ADMIN_PASSWORD`.
- Bản dev tắt TOTP (`MFA_ROLES=none`); trên production, ADMIN, HR và PAYROLL phải ghi danh TOTP.
- `make be-demo` **xoá sạch** cơ sở dữ liệu rồi nạp một công ty mẫu 5.000 người.
- `make fe-dev` chạy sau `make be-dev`, nên Next nhường cổng 3000 cho API và lấy cổng 3001.

### Firmware

```bash
. $IDF_PATH/export.sh
make usb-attach                               # WSL: gắn board 303a:1001 từ Windows sang
make fw-bench                                 # profile bench: -O2, có console
make flash PROFILE=bench PORT=/dev/ttyACM0    # nạp rồi mở monitor
make fw-log PROFILE=bench PORT=/dev/ttyACM0   # in log của board trong 30 s
```

| Profile | Dùng cho |
|---|---|
| `dev` | Gỡ lỗi: `-Og`, assert, heap poisoning, console; ghi màn chậm nên không dùng cho máy chạy thật |
| `bench` | Máy trên bàn và đo đạc: `-O2`, thống kê thời gian chạy, console |
| `prod` | Máy thật: `-O2`, log mức WARN, không console, MQTT bắt buộc TLS |
| `fleet` | Bản phát hành CI dựng từ `prod`: panic hay watchdog thì khởi động lại để lùi bản được |

- `prod` và `fleet` đọc thêm `firmware/sdkconfig.secrets`, file không vào git, giữ token để máy xin
  vé lần đầu.
- Cắm hai board cùng loại thì thêm `BUSID=` lấy từ `make usb-list`; `make fw-mac PORT=/dev/ttyACM0`
  cho biết đang cắm board nào.
- Câu nói và tiếng báo nằm ở phân vùng `assets`: `make fw-assets` đóng ảnh vào
  `firmware/build/assets.bin`, `make fw-part-write PART=assets IN=firmware/build/assets.bin PORT=…`
  ghi lên board.
- Test app trên board: `make fw-app APP=<đường dẫn>`, rồi `make fw-app-flash APP=<đường dẫn>`.
- Đối chứng runtime (KẾ HOẠCH §3 lớp 5): `make fw-bench-ai RUNTIME=espdl|tflm|tflm_ansi` dựng
  `test_apps/bench_ai`, `make fw-bench-ai-run` nạp và giữ log, `make runtime-report` sinh
  [`runtime_compare.md`](docs/measurements/runtime_compare.md).
- `make kiosk-runtime RUNTIME=tflm|espdl PORT=/dev/ttyACM0` đổi máy trên bàn giữa hai runtime trong
  một lệnh. Đổi runtime là đổi model nhận diện, nên sang TFLM thì máy phải lấy mặt lại.

### Model

Trọng số và dataset không nằm trong repo. Đường đi của một model:

```bash
make ml-sync                     # venv của ml/; máy không có GPU thì thêm TORCH=cpu
make data-fetch data-interim data-splits
make train-det ARGS="<config>"   # tương tự train-spoof, train-recog
make quantize RUN=artifacts/<nhánh>/runs/<run>
make export BRANCH=<nhánh> MODEL=<file .espdl> RUN_ID=<nhánh>/<run> ARENA_BYTES=0
make pack PORT=/dev/ttyACM0      # đóng models.bin, kiểm sha256 theo lock, ghi cả hai phân vùng
```

`make export` chép file vào `firmware/models/<nhánh>/` và cập nhật lock trong cùng một bước.

## Kiểm thử và CI

```bash
make lint         # mọi kiểm tra tĩnh CI chạy: tools/ và ruff
make typecheck    # tsc của backend và frontend
make check        # sinh lại từ contracts/, fail nếu file đã commit bị lệch
make ml-test      # pytest của ml/
make be-e2e       # e2e backend như CI: Postgres, Redis, EMQX dựng riêng (SPECS= để chọn suite)
```

| Workflow | Chạy khi | Làm gì |
|---|---|---|
| `contracts` | Mọi push | Kiểm schema, file sinh không lệch, header biên dịch được, các `tools/check_*` |
| `ml` | Đổi `ml/`, `contracts/` | ruff, pytest |
| `firmware` | Đổi `firmware/`, `contracts/`, `tools/` | Dựng bằng ESP-IDF 6.0.2; trên `main`, phiên bản mới thì dựng bản `fleet` và đăng lên API |
| `backend` | Push ngoài `main` hay pull request đổi `backend/`, `contracts/`; `deploy` gọi lại nó | Postgres, Redis, EMQX thật: migrate, seed, typecheck, e2e, build |
| `frontend` | Đổi `frontend/`, `contracts/` | typegen, tsc, build |
| `deploy` | `main` đổi `backend/`, `contracts/`, `deploy/` | Test backend, đẩy image lên GHCR, SSH vào VPS chạy `deploy.sh` |

## Triển khai

Push lên `main` là deploy.

- **API.** `deploy.yml` đẩy image `ghcr.io/dovanviet04112004/cckiosk-api:<sha>`, rồi `deploy.sh`
  trên VPS kéo image và chờ `/health`; API không khoẻ trong 120 s thì tự lùi về bản trước.
- **Dashboard.** Vercel dựng `frontend/` mỗi lần push.
- **Firmware.** `make release VER=<x.y.z>` nâng `PROJECT_VER`, dựng bản `fleet` như CI, commit và
  push `main`; CI đăng image lên máy chủ, release notes hai thứ tiếng lên dashboard và GitHub. ADMIN
  mời từng máy hoặc cả đội máy cập nhật trên dashboard; máy tải qua link có chữ ký và hạn dùng, ghi
  vào slot đang nghỉ, và lùi bản nếu bản mới không khởi động được. `make release-status` cho biết
  phiên bản và báo cáo OTA của từng máy.
- **Model.** `make models-release` đăng ảnh model mà `make pack` đã chạy trên máy bàn.
- **App Android.** `android/build.sh` dựng APK từ `twa-manifest.json`; khoá ký không nằm trong repo.
- **Sao lưu.** Mỗi đêm một bản dump, WAL đẩy liên tục; tất cả được nén, mã hoá bằng age rồi chép ra
  Cloudflare R2. Sao lưu quá hạn thì API gửi thư cho ADMIN.

Lần dựng đầu trên VPS không nằm trong CD: tài khoản SSH, `.env`, chứng thư broker, tài khoản dịch vụ
EMQX và tài khoản quản trị đầu tiên đều tạo tay (KẾ HOẠCH §4.8).

## Giới hạn hiện tại

- Secure Boot, mã hoá flash và mã hoá NVS chưa bật (E13-T3): người có máy trong tay đọc được vé của
  máy.
- FAR và FRR trên ảnh OV5640 của nhiều người chưa đo (E8-T12); ngưỡng nhận diện đặt theo benchmark
  công khai. Sàn độ nét của bước chống giả mới đo trên một tấm ảnh in trong một buổi.
- Trên VPS 1 vCPU, kỳ lương 5.000 người chưa chạy xong và tải 20 phiên đồng thời làm API sập
  (E14-T16).
- Bộ model chỉ dùng cho nghiên cứu, do giấy phép của một phần dataset (xem [Giấy phép](#giấy-phép)).

Backlog đầy đủ ở [docs/TASKS.md](docs/TASKS.md).

## Tài liệu

| File | Nội dung |
|---|---|
| [docs/KE_HOACH_face_attendance_esp32s3.md](docs/KE_HOACH_face_attendance_esp32s3.md) | Kiến trúc, nguồn sự thật: model, phần cứng, repo, task FreeRTOS, bộ nhớ, máy chủ, hệ nhân sự |
| [docs/TASKS.md](docs/TASKS.md) | Backlog 27 epic, mã task `E<epic>-T<số>` |
| [docs/adr/](docs/adr/) | Quyết định kiến trúc, mỗi quyết định một file |
| [docs/measurements/](docs/measurements/) | Số đo trên board: độ trễ, RAM, arena, parity, từng nhánh model |
| [docs/DPIA.md](docs/DPIA.md) | Đánh giá tác động xử lý dữ liệu cá nhân theo Điều 24 Nghị định 13/2023/NĐ-CP |
| [docs/DU_LIEU.md](docs/DU_LIEU.md) | Dataset đã tải và xử lý, dung lượng trên đĩa |
| [docs/FREERTOS.md](docs/FREERTOS.md) | Sổ kiểm lỗi đồng thời của firmware |
| [docs/thesis/](docs/thesis/) | Báo cáo đồ án (LaTeX, dựng bằng `make thesis`) và ghi chép thực nghiệm |

## Đóng góp

- Kế hoạch đi trước code: đổi kiến trúc thì sửa KẾ HOẠCH trước, rồi mới sửa code.
- Payload MQTT, model đang deploy và vector vàng chỉ sửa ở `contracts/`, rồi `make gen`.
- Hằng số nghiệp vụ, URL, cổng và secret có đúng một nguồn (KẾ HOẠCH §4.9), không gõ thẳng vào code.
- Không commit secret, `.env`, khoá, trọng số model, dataset hay ảnh khuôn mặt.
- Commit theo Conventional Commits, scope là đường dẫn khối: `firmware/svc_vision`,
  `backend/attendance`. Code, comment và commit viết tiếng Anh; tài liệu viết tiếng Việt.
- Trước khi đẩy: `make lint`, `make typecheck` và test của khối đã sửa.

## Giấy phép

Code trong repo theo giấy phép MIT, xem [LICENSE](LICENSE). Trọng số model và dataset không nằm
trong repo. Một phần dataset chỉ cho phép dùng cho nghiên cứu, nên bộ model hiện tại cũng chỉ dùng
cho nghiên cứu; ràng buộc của từng mắt xích ở KẾ HOẠCH §1.4.
