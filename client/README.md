# Client - Quan ly dia diem

Client viet bang C, su dung Winsock va giao thuc cua Server trong repo LTMMT.

## Chay chuong trinh

Tai thu muc goc:

```powershell
mkdir bin
gcc -std=c11 -Wall -Wextra -O2 -Iinclude client/main.c common/net.c common/proto.c -o bin/client.exe -lws2_32
gcc -std=c11 -Wall -Wextra -O2 -Iinclude server/*.c common/*.c -o bin/server.exe -lws2_32 -lbcrypt
```

Terminal 1:

```powershell
.\bin\server.exe 5500
```

Terminal 2:

```powershell
.\bin\client.exe 127.0.0.1 5500
```

## Chuc nang

Dang ky, dang nhap, dang xuat, them/xem/sua/xoa dia diem, ket ban, huy ket ban, tag dia diem va nhan thong bao.

## Kiem thu

```powershell
powershell -ExecutionPolicy Bypass -File .\client\checks\run_tests.ps1
powershell -ExecutionPolicy Bypass -File .\client\checks\smoke.ps1
```

Server hien tai chua co lenh quan ly danh muc dia diem va luu dia diem duoc chia se vao danh muc rieng.
