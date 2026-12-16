# Danh mục địa điểm trên Windows

Build từ thư mục gốc trong MSYS2 UCRT64 bằng `bash build.sh`. Khởi động `bin/server.exe`, sau đó mở `bin/client.exe`. Client hiển thị menu trong terminal. Nhập số rồi nhấn Enter để đăng ký, đăng nhập hoặc chọn chức năng. Client kết nối tới `127.0.0.1` cổng `5500`. Để chọn máy chủ khác, chạy `bin/client.exe HOST PORT`.

## Menu dòng lệnh

Sau khi đăng nhập, chọn 1–4 để xem, thêm, sửa hoặc xóa địa điểm; 5–9 để quản lý bạn bè; 10 để gắn thẻ; 11 để xem địa điểm được gắn thẻ; 12 để đăng xuất. Chọn 0 để thoát.

## GUI tùy chọn

Build bằng `make bin/client-gui.exe` trong MSYS2 UCRT64 và mở `bin/client-gui.exe`.

- Đăng ký tài khoản rồi đăng nhập trong cùng cửa sổ.
- Trong **Địa điểm**, nhập tên, địa chỉ và chọn danh mục để thêm. Chọn một dòng do mình sở hữu để sửa, xóa hoặc gắn thẻ. Có thể chọn nhiều bạn bè khi gắn thẻ.
- Trong **Bạn bè**, nhập tên tài khoản để gửi lời mời hoặc chọn một dòng để chấp nhận, từ chối hay hủy kết bạn.
- Mở **Được gắn thẻ** để xem địa điểm bạn bè đã chia sẻ. Nút **Làm mới** tải lại dữ liệu từ Server.

## Kiểm thử

Từ thư mục gốc, chạy các lệnh sau trong PowerShell với GCC trên PATH.

```powershell
powershell -ExecutionPolicy Bypass -File .\client\checks\run_tests.ps1
powershell -ExecutionPolicy Bypass -File .\client\checks\smoke.ps1
python client/checks/test_tag_notify.py
```
