# Giao thức danh mục địa điểm

Mỗi thông điệp TCP gồm 4 byte độ dài theo thứ tự big-endian và payload UTF-8. Cả bốn lệnh đều yêu cầu token đăng nhập.

| Yêu cầu | Phản hồi thành công |
|---|---|
| `CATEGORY_LIST\|token` | `OK\|categories\|FOOD;CAFE;CINEMA;FASHION` |
| `PLACE_ADD\|token\|name\|address\|category` | `OK\|place_add\|id` |
| `PLACE_EDIT\|token\|id\|name\|address\|category` | `OK\|edited` |
| `PLACE_LIST\|token` | `OK\|list` và một trường `id;owner;name;address;category;flag` sau mỗi dấu phân cách `\|` |

Client lấy danh sách từ Server khi mở bộ chọn. Các mã hiện tại gồm `FOOD` (ăn uống), `CAFE` (quán cà phê), `CINEMA` (rạp phim) và `FASHION` (thời trang). Server trả `ERR|bad_category` cho mã ngoài danh sách và `ERR|args` khi thiếu trường bắt buộc.

Ví dụ danh sách có hai địa điểm, trong đó địa điểm thứ hai là bản ghi cũ chưa được phân loại:

```text
OK|list|1;an;Quan May;12 Le Loi;CAFE;OWN|2;binh;Cho Cu;5 Tran Phu;;SHARED
```

Chỉ chủ sở hữu được sửa địa điểm. Khi sửa bản ghi cũ, chủ sở hữu chọn danh mục như khi tạo mới.
