# Hướng dẫn huấn luyện NNUE trên GitHub (từng ô, từng vòng)

Áp dụng cho workflow **"NNUE - sinh du lieu va huan luyen"** (`.github/workflows/nnue-train.yml`).
Mạng cố định H=256, kiểu tuyệt đối (mode 0). Không đổi những thứ đó.

---------------------------------------------------------------------

## 0. Chuẩn bị (làm một lần)

Repo phải có sẵn (ở gốc repo, cùng chỗ với engine.cpp):
- `engine.cpp`, `engine.h`, `nnue.h`, `nnue_simd.h`, `tables.inc`, `tuned_params.h` (nếu có)
- thư mục `nnue/` (gen_data.cpp, train.cpp, check_net.cpp, nngame.cpp, build_nngame.sh, gamefmt..., `net/`)
- `.github/workflows/nnue-train.yml`

QUAN TRỌNG: upload bản `nnue/gen_data.cpp` mới nhất. Bản cũ có lỗi: khi để `gen_with_net = 0`
nó vẫn dùng mạng nhúng sẵn trong engine thay vì HCE thuần. Bản mới sửa đúng.

Cách chạy: tab **Actions** → chọn **NNUE - sinh du lieu va huan luyen** (cột trái)
→ nút **Run workflow** (bên phải) → điền các ô → **Run workflow** (nút xanh).
Thời gian: khoảng 4-5 giờ. Có thể tắt máy, GitHub vẫn chạy.

---------------------------------------------------------------------

## 1. Ý nghĩa từng ô (theo thứ tự trên màn hình)

1. **minutes** (mặc định 210). Số phút sinh dữ liệu tự chơi. Tối đa khoảng 230, vì cả job giới hạn 350 phút
   (còn phải huấn luyện + đấu thử). Nếu có `prev_runs` (nhiều dữ liệu hơn) thì giảm xuống 150.
   Đặt 0 = không sinh dữ liệu mới (chỉ huấn luyện lại bằng dữ liệu cũ).
2. **ms** (15). Mỗi nước tự chơi nghĩ bao nhiêu ms. 15 = nhanh, nhiều thế. Giữ nguyên.
3. **depth** (5). Độ sâu tối đa khi tự chơi. Giữ nguyên.
4. **games_file**. Tệp ván cờ người trong repo (định dạng đọc của Book Tool), ví dụ `nnue/van.txt`.
   Để trống nếu không dùng. Xem mục 5.
5. **van_ms** (30), **van_depth** (6). Khi chấm điểm ván người. Chỉ có tác dụng nếu có games_file. Giữ nguyên.
6. **hidden** (256). Giữ 256. Nếu có `init_net` thì ô này bị bỏ qua (lấy cỡ của mạng cũ).
7. **epochs** (20). Số lượt học.
   Huấn luyện từ đầu: 20. Huấn luyện tiếp từ mạng cũ (có init_net): 12.
8. **lr** (2e-3). Tốc độ học. Huấn luyện từ đầu: 2e-3. Huấn luyện TIẾP từ mạng cũ (có init_net): 5e-4.
9. **lambda** (1.0). 1.0 = học theo điểm tìm kiếm của engine. Nhỏ hơn (0.7) = trộn thêm kết quả thắng/thua
   của ván. Giữ 1.0 với dữ liệu tự chơi. Chỉ cân nhắc 0.7 khi có ván người đủ nhiều (mục 5).
10. **mode** (0). Giữ 0 (mạng thay hẳn HCE).
11. **init_net**. Đường dẫn mạng `.bin` trong repo để huấn luyện TIẾP từ đó, ví dụ `nnue/net/net_256_v1.bin`.
    Để trống = huấn luyện từ số 0.
12. **gen_with_net** (0). 0 = tự chơi bằng HCE thuần. 1 = tự chơi bằng chính mạng ở `init_net`
    (chỉ có tác dụng nếu có init_net). Dữ liệu do mạng mạnh hơn chơi thì tốt hơn.
13. **extra_data**. Tệp `.knd` NHỎ có sẵn trong repo (cách nhau dấu cách). Thường để trống.
    Dữ liệu cũ nặng (~340 MB mỗi tệp) KHÔNG đưa lên repo được, dùng `prev_runs` bên dưới.
14. **prev_runs**. ID các lần chạy trước để nạp lại dữ liệu ngay trên GitHub, không cần upload.
    ID là số cuối trong URL của lần chạy: `.../actions/runs/`**`1234567890`**. Nhiều lần thì cách nhau dấu cách.
    Dữ liệu chỉ còn nếu lần chạy đó chưa hết hạn (lần cũ lưu 7 ngày, lần mới lưu 90 ngày).
15. **prev_max_files** (2). Lấy tối đa bao nhiêu tệp `.knd` từ MỖI lần chạy trước. Mỗi tệp khoảng 340 MB và
    huấn luyện đọc hết vào RAM (máy chủ khoảng 7 GB). Giữ 2. Đừng tăng khi chưa thử.
16. **compare_net**. Mạng cũ để mạng mới đấu thử. Điền mạng bạn đang dùng, ví dụ `nnue/net/net_256_v1.bin`.
17. **vgames** (80). Số ván mỗi trận thử (mạng mới với HCE, và mạng mới với compare_net). 0 = bỏ qua.
18. **vms** (100). ms mỗi nước khi đấu thử. Giữ nguyên.
19. **vs_hce** (0). 1 = đấu thêm với HCE thuần, 0 = chỉ so với compare_net (mặc định).

---------------------------------------------------------------------

## 2. Vòng 1 (lần đầu, chưa có mạng nào của bạn)

Điền:
- minutes `210`, ms `15`, depth `5`
- games_file: để trống (hoặc `nnue/van.txt` nếu có)
- hidden `256`, epochs `20`, lambda `1.0`, mode `0`
- init_net: **để trống**
- gen_with_net: `0`
- extra_data, prev_runs: để trống; prev_max_files `2`
- compare_net: mạng nhúng hiện tại, ví dụ `nnue/net/net_256_v0.bin`
- vgames `80`, vms `100`

Xong thì làm mục 4 (đọc kết quả, quyết định, đưa mạng vào .so).
Ghi lại ID lần chạy này (số trong URL), vòng sau cần.

---------------------------------------------------------------------

## 3. Vòng 2 trở đi (huấn luyện tiếp, dữ liệu do mạng của bạn tạo)

Điều kiện: repo đã có `nnue/net/net_256_v1.bin` (mạng tốt nhất hiện tại, xem mục 4).

Điền:
- minutes `150` (còn nhiều dữ liệu cũ nên có thể giảm; nếu lần trước chạy nhanh thì dùng 210)
- ms `15`, depth `5`
- games_file: để trống (hoặc ván người, xem mục 5)
- hidden: bất kỳ (bị bỏ qua), epochs **`12`**, lambda `1.0`, mode `0`
- init_net: **`nnue/net/net_256_v1.bin`**
- gen_with_net: **`1`**
- extra_data: để trống
- prev_runs: **ID của lần chạy ngay trước** (ví dụ `1234567890`)
- prev_max_files: `2`
- compare_net: **`nnue/net/net_256_v1.bin`** (mạng mới phải thắng mạng này)
- vgames `80`, vms `100`

Vòng 3, 4...: giống vòng 2 nhưng đổi số phiên bản:
- init_net và compare_net = mạng tốt nhất hiện tại (`net_256_v2.bin`, `net_256_v3.bin`...)
- prev_runs = ID lần chạy ngay trước (hoặc 2 lần gần nhất, nhưng xem giới hạn RAM ở mục 6)

Không gom hết dữ liệu mọi vòng. Dữ liệu của mạng yếu cũ ngày càng kém giá trị, và RAM/thời gian có hạn.
Chỉ cần 1-2 lần chạy gần nhất.

---------------------------------------------------------------------

## 4. Sau khi chạy xong: đọc kết quả và đưa vào .so

1. Mở lần chạy → kéo xuống **Summary**. Có 2 dòng:
   - `NNUE moi vs HCE: ... diem X%`
   - `NNUE moi vs mang cu: ... diem Y%`
2. Mục **Artifacts** (cuối trang): tải `nnue-ket-qua` (zip), giải nén. Bên trong có:
   `net.bin`, `nnue_net.inc`, `check.log`, `train.log`, các báo cáo trận thử.
3. Mở `check.log`. Phải có dòng **"lech toi da 0 cp"**. Nếu không, KHÔNG dùng mạng này, gửi log cho tôi.
4. Quyết định: nếu Y (vs mạng cũ) **trên 55%** thì dùng mạng mới. Nếu không thì giữ mạng cũ.
   Với 80 ván, kết quả trong 45-55% là hòa, không đủ để kết luận.
5. Nếu dùng mạng mới:
   a. Upload `net.bin` thành `nnue/net/net_256_v2.bin` (đổi tên theo vòng; vòng 2 = v2).
   b. Upload `nnue_net.inc` vào GỐC repo, đè lên file cũ.
   c. `build-so` tự chạy lại (vì `nnue_net.inc` nằm trong danh sách kích hoạt). Chờ bước xanh.
   d. Tải artifact `kamiengine-so`, lấy `libs/arm64-v8a/libkamiengine.so` và `libs/armeabi-v7a/libkamiengine.so`,
      thay vào app.
   e. Mở "Cấu hình máy" trong app: dòng NNUE phải hiện `mạng` với id mới (v1 là `b9871415`).
6. Dữ liệu `.knd`: KHÔNG cần tải về. Nó nằm sẵn trong artifact `nnue-du-lieu-knd` của lần chạy đó (lưu 90 ngày).
   Vòng sau chỉ cần điền ID của lần chạy này vào `prev_runs`.

---------------------------------------------------------------------

## 5. Dùng ván cờ người (tùy chọn, tăng chất lượng)

1. Đưa các ván vào một tệp văn bản `nnue/van.txt`. Định dạng đọc giống Book Tool: nhiều ván,
   ngăn cách bằng dòng `...` hoặc `…`. Hỗ trợ mọi kiểu ghi nước đi của Book Tool.
2. Trong ô `games_file` điền `nnue/van.txt`. `van_ms` và `van_depth` giữ nguyên (30 và 6).
3. Ván có ghi kết quả (thắng/thua/hòa) thì có thể đặt `lambda = 0.7` để học thêm từ kết quả. Không có kết quả giữ 1.0.
4. Nếu `gen_with_net = 1`, ván người cũng được chấm điểm bằng mạng `init_net`.

---------------------------------------------------------------------

## 6. Giới hạn và lỗi thường gặp

- **Hết RAM / job bị hủy ở bước "Huan luyen":** dữ liệu quá nhiều. Giảm `prev_max_files` xuống 1, hoặc bỏ `prev_runs`.
  Mỗi 1 triệu thế khoảng 56 MB; 24 triệu thế khoảng 1,4 GB (trainer cần nhiều gấp vài lần trong RAM).
- **Quá 350 phút:** giảm `minutes` (ví dụ 150), hoặc giảm `epochs`.
- **Bước "Nap lai du lieu" báo lỗi:** ID sai, hoặc dữ liệu của lần đó đã hết hạn (7 ngày với lần cũ).
  Khi đó bỏ `prev_runs` và chỉ dùng dữ liệu mới.
- **"vs mang cu" dưới 55%:** mạng chưa tiến bộ thêm. Thử: tăng `minutes`, thêm ván người, hoặc dừng (đã bão hòa).
- **`init_net` báo không tìm thấy:** chưa upload `nnue/net/net_256_vN.bin`, hoặc gõ sai đường dẫn (phân biệt chữ hoa thường).
- **Build `.so` báo đỏ ở "Kiem tra NNUE" hoặc "Kiem tra NEON":** đừng dùng bản `.so` đó, gửi log cho tôi.
- Lúc nào cũng giữ `hidden 256` và `mode 0`. Đổi 2 thứ này làm mạng cũ không dùng tiếp được.

---------------------------------------------------------------------

## 7. Đấu thử riêng hai mạng bất kỳ (không huấn luyện)

Workflow **"NNUE - tran thu 2 mang"** (`nnue-match.yml`):
- net_a: mạng A (ví dụ `nnue/net/net_256_v2.bin`), mix_a `100`
- net_b: mạng B, hoặc `-` để đấu với HCE thuần, mix_b `100`
- games `100`, ms `100`
Dùng khi muốn so hai mạng cũ với nhau mà không chạy lại huấn luyện.

---------------------------------------------------------------------

## 8. Chỉnh tham số tìm kiếm cho NNUE (workflow "NNUE - chinh tham so tim kiem")

Các ngưỡng cắt tỉa / giảm độ sâu của engine từng được chọn cho HCE. Workflow này dò lại 13 tham số cho mạng NNUE bằng SPSA
(hai bản engine khác tham số đấu nhau hàng trăm ván, tham số dịch dần về phía bản thắng).

13 tham số (đều là HỆ SỐ NHÂN quanh giá trị mặc định): ngưỡng futility d=1,2,3; giới hạn LMP d=1,2,3; lề điểm tĩnh;
lề null-move; lề razor; QDELTA; ngưỡng history giảm LMR; độ sâu tự do null-move; hệ số bảng LMR.

Chạy: Actions → **NNUE - chinh tham so tim kiem** → Run workflow:
- hours `4` (job tối đa 350 phút; còn phải kiểm chứng 300 ván)
- games `48` (ván mỗi vòng SPSA), ms `50`
- net: để TRỐNG (dùng đúng mạng đang nhúng trong `nnue_net.inc`; tune cho mạng nào thì dùng mạng đó)
- c0 `0.10`, a0 `0.03` (giữ nguyên)
- vgames `300`, vms `100`

Đọc kết quả (Summary): dòng "Mac dinh X - hoa Y - da chinh Z | diem ban chinh ...".
- Từ 53% trở lên (và Elo dương rõ so với sai số): dùng. Tải artifact `tham-so-tim-kiem`, lấy `tuned_search.h`, upload vào GỐC repo
  (cạnh engine.cpp). `build-so` tự chạy lại và `.so` dùng tham số mới.
- Dưới 53%: bỏ qua, không upload gì. Engine vẫn dùng giá trị mặc định.
- Muốn quay về mặc định sau này: xóa `tuned_search.h` khỏi repo.

Lưu ý: nếu sau này đổi mạng NNUE khác nhiều, nên chỉnh lại. Mức tăng thường nhỏ (vài Elo đến vài chục Elo); đừng tin con số khi sai số lớn hơn nó.

## 9. Thử mạng H=512 (mạng lớn gấp đôi)

Engine/trainer/check_net hỗ trợ H=512 (HMAX=512). File `.bin` ≈ 1.31 MB, `nnue_net.inc` ≈ 4.1 MB. Mạng 256 vẫn chạy y như cũ.

**Chạy huấn luyện (từ đầu, không kế thừa được từ mạng 256):**

| Ô | Giá trị |
|---|---|
| minutes | `0` |
| hidden | `512` |
| init_net | **để trống** (bắt buộc: có init_net thì H bị lấy theo mạng đó) |
| compare_net | `nnue/net/net_256_v6.bin` |
| prev_runs | tất cả các vòng có dữ liệu (càng nhiều càng tốt, RAM ~7 GB ≈ 50 triệu vị trí) |
| prev_max_files | `2` |
| epochs | `20` |
| lr | `2e-3` |
| lambda | `1.0` |
| vgames | `200`, vms `100`, vs_hce `0` |

Các ô còn lại để mặc định. Huấn luyện chậm khoảng 2 lần (21 triệu vị trí ≈ 80 s/epoch).

**Đánh giá:** chỉ thay nếu đấu v6 ≥ 55% với 200 ván VÀ đo tốc độ trong app không giảm quá nhiều (dự kiến chậm hơn khoảng 25%). Cách thử: upload `nnue_net.inc` của lần 512 lên repo (ghi đè), build-so, đo tốc độ. Muốn quay lại 256: upload lại `nnue_net.inc` của v6.
