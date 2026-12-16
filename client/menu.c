#define _WIN32_WINNT 0x0600
#include "net.h"
#include "proto.h"
#include "validate.h"
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TIMEOUT_MS 15000

typedef struct {
    SOCKET sock;
    HANDLE thread;
    HANDLE event;
    CRITICAL_SECTION lock;
    int connected;
    int waiting;
    int ready;
    char reply[MAX_FRAME + 1];
    char token[64];
    char username[32];
} Client;

static Client client;
static HWND gui_window;
static wchar_t gui_notice[512];

static int input_line(const char *label, char *s, int cap) {
    printf("%s", label);
    fflush(stdout);
    if (!fgets(s, cap, stdin)) return 0;
    int n = (int)strlen(s);
    if (n && s[n - 1] == '\n') {
        s[n - 1] = '\0';
        if (n > 1 && s[n - 2] == '\r') s[n - 2] = '\0';
        return 1;
    }
    if (!feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        puts("Du lieu qua dai.");
        return -1;
    }
    return 1;
}

static int input_value(const char *label, char *s, int cap, int mode) {
    while (1) {
        int r = input_line(label, s, cap);
        if (r == 0) return 0;
        if (r < 0) continue;
        int ok = mode == 1 ? valid_user(s) : mode == 2 ? valid_id(s) : valid_text(s, 240);
        if (ok) return 1;
        puts("Du lieu khong hop le, vui long nhap lai.");
    }
}

static int input_password(char *s, int cap) {
    DWORD mode;
    if (!GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode))
        return input_line("Mat khau: ", s, cap) == 1 && valid_password(s);
    while (1) {
        int n = 0;
        printf("Mat khau: ");
        fflush(stdout);
        while (1) {
            int c = _getch();
            if (c == 13) break;
            if (c == 3 || c == 26) { putchar('\n'); return 0; }
            if (c == 8 && n > 0) { n--; printf("\b \b"); continue; }
            if (c == 0 || c == 224) { _getch(); continue; }
            if (c >= 32 && c <= 126 && n < cap - 1) {
                s[n++] = (char)c;
                putchar('*');
            }
        }
        s[n] = '\0';
        putchar('\n');
        if (valid_password(s)) return 1;
        puts("Mat khau khong hop le.");
    }
}

static int input_choice(void) {
    char s[20];
    if (input_line("Chon: ", s, sizeof(s)) != 1) return -1;
    char *end;
    long n = strtol(s, &end, 10);
    if (end == s || *end != '\0' || n < 0 || n > 99) return -2;
    return (int)n;
}

static DWORD WINAPI receive_thread(LPVOID arg) {
    Client *c = (Client *)arg;
    char *buf = (char *)malloc(MAX_FRAME + 1);
    if (buf) {
        while (1) {
            int len = 0;
            if (recv_frame(c->sock, buf, MAX_FRAME, &len) <= 0 || len <= 0) break;
            buf[len] = '\0';
            if (strncmp(buf, "NOTIFY|", 7) == 0) {
                if (gui_window) {
                    EnterCriticalSection(&c->lock);
                    MultiByteToWideChar(CP_UTF8, 0, buf, -1, gui_notice, 512);
                    LeaveCriticalSection(&c->lock);
                    PostMessageW(gui_window, WM_APP + 1, 0, 0);
                }
                printf("\n[Thong bao] %s\n", buf);
                fflush(stdout);
                continue;
            }
            EnterCriticalSection(&c->lock);
            if (c->waiting) {
                strcpy(c->reply, buf);
                c->ready = 1;
                SetEvent(c->event);
            }
            LeaveCriticalSection(&c->lock);
        }
        free(buf);
    }
    EnterCriticalSection(&c->lock);
    c->connected = 0;
    SetEvent(c->event);
    LeaveCriticalSection(&c->lock);
    puts("\nDa mat ket noi voi Server.");
    return 0;
}

static int connect_server(const char *host, const char *port) {
    struct addrinfo hints = {0};
    struct addrinfo *list = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    if (getaddrinfo(host, port, &hints, &list) != 0) return 0;
    client.sock = INVALID_SOCKET;
    for (struct addrinfo *p = list; p; p = p->ai_next) {
        SOCKET s = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s == INVALID_SOCKET) continue;
        if (connect(s, p->ai_addr, (int)p->ai_addrlen) == 0) {
            client.sock = s;
            break;
        }
        closesocket(s);
    }
    freeaddrinfo(list);
    if (client.sock == INVALID_SOCKET) return 0;
    client.connected = 1;
    client.thread = CreateThread(NULL, 0, receive_thread, &client, 0, NULL);
    if (!client.thread) {
        closesocket(client.sock);
        client.sock = INVALID_SOCKET;
        client.connected = 0;
        return 0;
    }
    printf("Da ket noi den %s:%s\n", host, port);
    return 1;
}

static int is_connected(void) {
    EnterCriticalSection(&client.lock);
    int result = client.connected;
    LeaveCriticalSection(&client.lock);
    return result;
}

static int send_command(int n, const char *args[], char *out) {
    char message[2048];
    int len = proto_format(message, sizeof(message), n, args);
    if (len <= 0) return 0;
    EnterCriticalSection(&client.lock);
    if (!client.connected || client.waiting) {
        LeaveCriticalSection(&client.lock);
        puts("Khong the gui lenh.");
        return 0;
    }
    client.waiting = 1;
    client.ready = 0;
    ResetEvent(client.event);
    LeaveCriticalSection(&client.lock);

    if (send_frame(client.sock, message, len) != len + 4) {
        EnterCriticalSection(&client.lock);
        client.connected = 0;
        client.waiting = 0;
        LeaveCriticalSection(&client.lock);
        shutdown(client.sock, SD_BOTH);
        puts("Gui lenh that bai.");
        return 0;
    }
    DWORD result = WaitForSingleObject(client.event, TIMEOUT_MS);
    EnterCriticalSection(&client.lock);
    int ok = result == WAIT_OBJECT_0 && client.ready;
    if (ok) strcpy(out, client.reply);
    client.waiting = 0;
    LeaveCriticalSection(&client.lock);
    if (!ok) {
        shutdown(client.sock, SD_BOTH);
        if (result == WAIT_TIMEOUT)
    puts("Het thoi gian cho phan hoi tu Server.");
        else
    puts("Mat ket noi khi dang cho phan hoi.");
    }
    return ok;
}


static int show_result(const char *reply) {
    if (strncmp(reply, "ERR|", 4) == 0) {
        const char *error = reply + 4;
        const char *msg = error;

        if (strcmp(error, "bad_pw") == 0)
            msg = "Sai mat khau.";
        else if (strcmp(error, "no_user") == 0)
            msg = "Tai khoan khong ton tai.";
        else if (strcmp(error, "exists") == 0)
            msg = "Du lieu da ton tai.";
        else if (strcmp(error, "bad_user") == 0)
            msg = "Ten tai khoan khong hop le.";
        else if (strcmp(error, "empty") == 0)
            msg = "Du lieu khong duoc de trong.";
        else if (strcmp(error, "args") == 0)
            msg = "Thieu tham so.";
        else if (strcmp(error, "auth") == 0)
            msg = "Phien dang nhap khong hop le.";
        else if (strcmp(error, "no_id") == 0)
            msg = "Khong tim thay dia diem.";
        else if (strcmp(error, "not_owner") == 0)
            msg = "Ban khong co quyen sua hoac xoa dia diem.";
        else if (strcmp(error, "no_place") == 0)
            msg = "Dia diem khong ton tai.";
        else if (strcmp(error, "not_friend") == 0)
            msg = "Hai tai khoan chua ket ban.";
        else if (strcmp(error, "self") == 0)
            msg = "Khong the thuc hien voi chinh minh.";
        else if (strcmp(error, "no_req") == 0)
            msg = "Khong tim thay loi moi ket ban.";
        else if (strcmp(error, "no_rel") == 0)
            msg = "Khong tim thay quan he ban be.";
        else if (strcmp(error, "state") == 0)
            msg = "Trang thai loi moi khong hop le.";
        else if (strcmp(error, "io") == 0)
            msg = "Server khong the doc ghi du lieu.";
        else if (strcmp(error, "sess") == 0)
            msg = "Khong tao duoc phien dang nhap.";
        else if (strcmp(error, "unknown_cmd") == 0)
            msg = "Lenh khong duoc ho tro.";

        printf("Loi: %s\n", msg);

        if (strcmp(error, "auth") == 0) {
            client.token[0] = '\0';
            client.username[0] = '\0';
        }
        return 0;
    }

    if (strncmp(reply, "OK|", 3) == 0) {
        printf("Thanh cong: %s\n", reply + 3);
        return 1;
    }

    printf("Phan hoi: %s\n", reply);
    return 0;
}


static void show_list(const char *reply, const char *type) {
    if (strcmp(reply, "OK|empty") == 0) { puts("Danh sach rong."); return; }
    char prefix[32];
    snprintf(prefix, sizeof(prefix), "OK|%s", type);
    int n = (int)strlen(prefix);
    if (strncmp(reply, prefix, n) != 0 || (reply[n] && reply[n] != '|')) {
        show_result(reply);
        return;
    }
    const char *p = reply + n;
    if (!*p) { puts("Danh sach rong."); return; }
    if (strcmp(type, "list") == 0) puts("   ID | Chủ sở hữu | Tên | Địa chỉ | Danh mục | Quyền");
    if (!strcmp(type, "friends")) puts("   Tài khoản | Trạng thái | Chiều lời mời");
    if (!strcmp(type, "tags")) puts("   ID | Người gắn thẻ | Tên | Địa chỉ");
    int count = 0;
    while (*p == '|') {
        p++;
        const char *end = strchr(p, '|');
        if (!end) end = p + strlen(p);
        printf("%d. ", ++count);
        for (const char *q = p; q < end; q++) {
            if (*q == ';') printf(" | ");
            else putchar(*q);
        }
        putchar('\n');
        p = end;
    }
}

static void register_user(void) {
    char user[64], pass[128], reply[MAX_FRAME + 1];
    if (!input_value("Tai khoan: ", user, sizeof(user), 1) ||
        !input_password(pass, sizeof(pass))) return;
    const char *args[] = {"REGISTER", user, pass};
    if (send_command(3, args, reply)) show_result(reply);
    memset(pass, 0, sizeof(pass));
}

static void login_user(void) {
    char user[64], pass[128], reply[MAX_FRAME + 1];
    if (!input_value("Tai khoan: ", user, sizeof(user), 1) ||
        !input_password(pass, sizeof(pass))) return;
    const char *args[] = {"LOGIN", user, pass};
    int ok = send_command(3, args, reply);
    memset(pass, 0, sizeof(pass));
    if (!ok) return;
    if (strncmp(reply, "OK|login|", 9) == 0 && strlen(reply + 9) == 32) {
        strcpy(client.token, reply + 9);
        strcpy(client.username, user);
        printf("Đăng nhập thanh cong: %s\n", user);
    } else show_result(reply);
}

static void logout_user(void) {
    char reply[MAX_FRAME + 1];
    const char *args[] = {"LOGOUT"};
    if (send_command(1, args, reply)) show_result(reply);
    client.token[0] = '\0';
    client.username[0] = '\0';
}

static void place_list(void) {
    char reply[MAX_FRAME + 1];
    const char *args[] = {"PLACE_LIST", client.token};
    if (send_command(2, args, reply)) show_list(reply, "list");
}

static int pick_category(char selected[32]) {
    const char *args[] = {"CATEGORY_LIST", client.token};
    char reply[MAX_FRAME + 1];
    if (!send_command(2, args, reply)) return 0;
    if (strncmp(reply, "OK|categories|", 14) != 0) {
        show_result(reply);
        return 0;
    }
    char *codes[64];
    int count = 0;
    for (char *code = reply + 14; code; ) {
        char *next = strchr(code, ';');
        if (next) *next++ = 0;
        if (!valid_text(code, 31) || count == 64) {
            puts("Danh sach danh muc khong hop le.");
            return 0;
        }
        codes[count++] = code;
        const char *label = code;
        if (!strcmp(code, "FOOD")) label = "Ăn uống";
        else if (!strcmp(code, "CAFE")) label = "Quán cà phê";
        else if (!strcmp(code, "CINEMA")) label = "Rạp phim";
        else if (!strcmp(code, "FASHION")) label = "Thời trang";
        printf("%d. %s\n", count, label);
        code = next;
    }
    char choice[16];
    if (!input_value("Chon danh muc: ", choice, sizeof(choice), 2)) return 0;
    int index = atoi(choice);
    if (index < 1 || index > count) {
        puts("Lua chon khong hop le.");
        return 0;
    }
    strcpy(selected, codes[index - 1]);
    return 1;
}

static void place_add(void) {
    char name[256], addr[256], reply[MAX_FRAME + 1];
    if (!input_value("Ten dia diem: ", name, sizeof(name), 0) ||
        !input_value("Dia chi: ", addr, sizeof(addr), 0)) return;
    char category[32];
    if (!pick_category(category)) return;
    const char *args[] = {"PLACE_ADD", client.token, name, addr, category};
    if (send_command(5, args, reply)) show_result(reply);
}

static void place_edit(void) {
    char id[32], name[256], addr[256], reply[MAX_FRAME + 1];
    if (!input_value("ID: ", id, sizeof(id), 2) ||
        !input_value("Ten moi: ", name, sizeof(name), 0) ||
        !input_value("Dia chi moi: ", addr, sizeof(addr), 0)) return;
    char category[32];
    if (!pick_category(category)) return;
    const char *args[] = {"PLACE_EDIT", client.token, id, name, addr, category};
    if (send_command(6, args, reply)) show_result(reply);
}

static void place_delete(void) {
    char id[32], yes[8], reply[MAX_FRAME + 1];
    if (!input_value("ID: ", id, sizeof(id), 2)) return;
    if (input_line("Xóa địa điểm nay? (y/n): ", yes, sizeof(yes)) != 1 || strcmp(yes, "y") != 0) return;
    const char *args[] = {"PLACE_DEL", client.token, id};
    if (send_command(3, args, reply)) show_result(reply);
}

static void friend_list(void) {
    char reply[MAX_FRAME + 1];
    const char *args[] = {"FRIEND_LIST", client.token};
    if (send_command(2, args, reply)) show_list(reply, "friends");
}


static void friend_action(const char *cmd) {
    char user[64], reply[MAX_FRAME + 1];
    if (!input_value("Tai khoan ban be: ", user, sizeof(user), 1)) return;

    if (strcmp(cmd, "UNFRIEND") == 0) {
        char confirm[8];
        if (input_line("Ban co chac muon huy ket ban? (y/n): ",
                       confirm, sizeof(confirm)) != 1 ||
            strcmp(confirm, "y") != 0) {
            puts("Da huy thao tac.");
            return;
        }
    }

    const char *args[] = {cmd, client.token, user};
    if (send_command(3, args, reply)) show_result(reply);
}


/* Keep the first field of each eligible row, separated by spaces.
   Place IDs and usernames cannot contain spaces. */
static int tag_options(const char *cmd, const char *prefix, char *options) {
    char reply[MAX_FRAME + 1];
    const char *args[] = {cmd, client.token};
    if (!send_command(2, args, reply)) return 0;
    size_t n = strlen(prefix);
    if (strncmp(reply, prefix, n) || (reply[n] && reply[n] != '|')) {
        show_result(reply);
        return 0;
    }
    options[0] = 0;
    char *out = options;
    int places = strcmp(cmd, "PLACE_LIST") == 0;
    char *ctx = NULL;
    for (char *row = strtok_s(reply + n, "|", &ctx); row; row = strtok_s(NULL, "|", &ctx)) {
        char *fields = strchr(row, ';');
        if (!fields) continue;
        *fields++ = 0;
        const char *flag = strrchr(fields, ';');
        if (places ? (!flag || strcmp(flag, ";OWN")) : strncmp(fields, "ACCEPTED;", 9)) continue;
        if (places) {
            char *name = strchr(fields, ';');
            if (!name) continue;
            ++name;
            name[strcspn(name, ";")] = 0;
            printf("  %s. %s\n", row, name);
        } else printf("  %s\n", row);
        if (out != options) *out++ = ' ';
        size_t len = strlen(row);
        memcpy(out, row, len + 1);
        out += len;
    }
    if (!*options) puts(places ? "Bạn chưa có địa điểm." : "Bạn chưa có bạn bè để gắn thẻ.");
    return *options != 0;
}

static int has_option(const char *options, const char *value) {
    size_t n = strlen(value);
    while (*options) {
        size_t len = strcspn(options, " ");
        if (n == len && !strncmp(options, value, len)) return 1;
        options += len;
        if (*options) ++options;
    }
    return 0;
}

static void place_tag(void) {
    char options[MAX_FRAME + 1], reply[MAX_FRAME + 1], id[32], names[512];
    puts("Địa điểm của bạn");
    if (!tag_options("PLACE_LIST", "OK|list", options)) return;
    if (!input_value("Chọn ID địa điểm: ", id, sizeof(id), 2)) return;
    if (!has_option(options, id)) { puts("ID ngoài danh sách."); return; }
    puts("Bạn bè có thể gắn thẻ");
    if (!tag_options("FRIEND_LIST", "OK|friends", options)) return;
    if (input_line("Nhập các tài khoản, cách nhau bằng dấu cách: ", names, sizeof(names)) != 1) return;
    char *selected[sizeof(names)/2], *ctx = NULL;
    int count = 0;
    for (char *user = strtok_s(names, " \t", &ctx); user; user = strtok_s(NULL, " \t", &ctx)) {
        if (!has_option(options, user)) { printf("Ngoài danh sách: %s\n", user); return; }
        int i = 0;
        while (i < count && strcmp(selected[i], user)) ++i;
        if (i == count) selected[count++] = user;
    }
    for (int i = 0; i < count; ++i) {
        const char *args[] = {"PLACE_TAG", client.token, id, selected[i]};
        if (!send_command(4, args, reply)) return;
        printf("%s: ", selected[i]);
        if (!show_result(reply)) return;
    }
}

static void tag_list(void) {
    char reply[MAX_FRAME + 1];
    const char *args[] = {"TAG_LIST", client.token};
    if (send_command(2, args, reply)) show_list(reply, "tags");
}

static void menu(void) {
    if (!client.token[0]) {
        puts("\n=== QUẢN LÝ ĐỊA ĐIỂM ===");
        puts("1. Đăng ký");
        puts("2. Đăng nhập");
        puts("0. Thoát");
    } else {
        printf("\n=== %s ===\n", client.username);
        puts("1. Xem địa điểm");
        puts("2. Thêm địa điểm");
        puts("3. Sửa địa điểm");
        puts("4. Xóa địa điểm");
        puts("5. Xem bạn bè và lời mời");
        puts("6. Gửi lời mời kết bạn");
        puts("7. Chấp nhận lời mời");
        puts("8. Từ chối lời mời");
        puts("9. Hủy kết bạn");
        puts("10. Gắn thẻ bạn bè vào địa điểm");
        puts("11. Xem địa điểm được gắn thẻ");
        puts("12. Đăng xuất");
        puts("0. Thoát");
    }
}

static int probe_server(void) {
    char reply[MAX_FRAME + 1];
    const char *args[] = {"UNKNOWN_COMMAND"};
    if (!send_command(1, args, reply)) return 1;
    printf("%s\n", reply);
    return strcmp(reply, "ERR|unknown_cmd") != 0;
}

static int console_main(int argc, char *argv[]) {
    const char *host = "127.0.0.1";
    const char *port = "5500";
    int probe = argc > 1 && strcmp(argv[1], "--probe") == 0;
    if (probe) {
        if (argc > 2) host = argv[2];
        if (argc > 3) port = argv[3];
    } else {
        if (argc > 1) host = argv[1];
        if (argc > 2) port = argv[2];
    }
    if (net_startup() != 0) { puts("Loi khoi tao Winsock."); return 1; }
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    memset(&client, 0, sizeof(client));
    InitializeCriticalSection(&client.lock);
    client.event = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!client.event || !connect_server(host, port)) {
        puts("Khong ket noi duoc Server.");
        if (client.event) CloseHandle(client.event);
        DeleteCriticalSection(&client.lock);
        net_cleanup();
        return 1;
    }

    int result = 0;
    if (probe) result = probe_server();
    else while (is_connected()) {
        menu();
        int ch = input_choice();
        if (ch == 0 || ch == -1) break;
        if (!client.token[0]) {
            if (ch == 1) register_user();
            else if (ch == 2) login_user();
            else puts("Lua chon khong hop le.");
        } else {
            switch (ch) {
                case 1: place_list(); break;
                case 2: place_add(); break;
                case 3: place_edit(); break;
                case 4: place_delete(); break;
                case 5: friend_list(); break;
                case 6: friend_action("FRIEND_REQ"); break;
                case 7: friend_action("FRIEND_ACCEPT"); break;
                case 8: friend_action("FRIEND_REJECT"); break;
                case 9: friend_action("UNFRIEND"); break;
                case 10: place_tag(); break;
                case 11: tag_list(); break;
                case 12: logout_user(); break;
                default: puts("Lua chon khong hop le.");
            }
        }
    }
    if (client.sock != INVALID_SOCKET) {
        shutdown(client.sock, SD_BOTH);
        if (client.thread) {
            WaitForSingleObject(client.thread, INFINITE);
            CloseHandle(client.thread);
        }
        closesocket(client.sock);
    }
    CloseHandle(client.event);
    DeleteCriticalSection(&client.lock);
    net_cleanup();
    return result;
}

#ifdef LOCATION_GUI
#include "window.h"
#else
int main(int argc, char **argv) {
    return console_main(argc, argv);
}
#endif
