/* Native window backed by the same TCP session as the command-line probe. */
enum { LOGIN=101, REGISTER, PLACES, FRIENDS, TAGS, LOGOUT, REFRESH, ADD, EDIT, DEL, INVITE, ACCEPT, REJECT, UNFRIEND, TAG };
static HWND name_box, address_box, categories, rows, recipients, status;
static int active_page;
static HFONT window_font;
static const char *host, *port;
static HWND control(const wchar_t *type,const wchar_t *label,DWORD style,int x,int y,int width,int height,int id) {
    HWND h=CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|style,x,y,width,height,gui_window,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(h,WM_SETFONT,(WPARAM)window_font,TRUE);
    return h;
}
static void btn(int id,const wchar_t *label,int x,int y,int width) {
    control(L"BUTTON",label,WS_TABSTOP,x,y,width,32,id);
}
static HWND entry(const wchar_t *label,int x,int y,int width,DWORD style) {
    control(L"STATIC",label,0,x,y,width,22,0);
    return control(L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL|style,x,y+24,width,28,0);
}
static int value(HWND h,char *out,int cap) {
    wchar_t text[512];
    return GetWindowTextLengthW(h)<512 && GetWindowTextW(h,text,512)>0 && WideCharToMultiByte(CP_UTF8,0,text,-1,out,cap,NULL,NULL)>0;
}
static int exchange(int n,const char **args,char *reply) {
    if (!send_command(n,args,reply)) { SetWindowTextW(status,L"Mất kết nối. Hãy mở lại ứng dụng."); return 0; }
    if (!strncmp(reply,"OK|",3)) return 1;
    wchar_t reason[256]={0}; MultiByteToWideChar(CP_UTF8,0,reply,-1,reason,256); SetWindowTextW(status,reason); return 0;
}
static void load_list(HWND box,const char *command,int combo,int accepted) {
    const char *args[]={command,client.token}; char reply[MAX_FRAME+1];
    SendMessageW(box,combo?CB_RESETCONTENT:LB_RESETCONTENT,0,0);
    if (!exchange(2,args,reply)) return;
    char *items=strchr(reply+3,'|'), *ctx=NULL;
    if (!items) return;
    for (char *s=strtok_s(items+1,combo?";":"|",&ctx);s;s=strtok_s(NULL,combo?";":"|",&ctx)) {
        if (accepted) {
            char *state=strchr(s,';');
            if (!state || strncmp(state,";ACCEPTED;",10)) continue;
            *state=0;
        }
        wchar_t text[2048];
        if (MultiByteToWideChar(CP_UTF8,0,s,-1,text,2048)) SendMessageW(box,combo?CB_ADDSTRING:LB_ADDSTRING,0,(LPARAM)text);
    }
    if (combo) SendMessageW(box,CB_SETCURSEL,0,0);
}
static void refresh(void) {
    load_list(rows,active_page==PLACES?"PLACE_LIST":active_page==FRIENDS?"FRIEND_LIST":"TAG_LIST",0,0);
    if (active_page==PLACES) { load_list(categories,"CATEGORY_LIST",1,0); load_list(recipients,"FRIEND_LIST",0,1); }
}
static void page(int next) {
    HWND h;
    while ((h=GetWindow(gui_window,GW_CHILD))) DestroyWindow(h);
    active_page=next;
    status=control(L"STATIC",L"",0,20,478,674,45,0);
    if (next==LOGIN) {
        control(L"STATIC",L"Tài khoản địa điểm",0,32,35,340,30,0);
        name_box=entry(L"Tên tài khoản",32,90,310,0); address_box=entry(L"Mật khẩu",32,160,310,ES_PASSWORD);
        btn(LOGIN,L"Đăng nhập",32,243,145); btn(REGISTER,L"Đăng ký",190,243,150); SetFocus(name_box); return;
    }
    btn(PLACES,L"Địa điểm",20,14,126); btn(FRIENDS,L"Bạn bè",154,14,110); btn(TAGS,L"Được gắn thẻ",272,14,146); btn(LOGOUT,L"Đăng xuất",560,14,135);
    const wchar_t *heading=next==PLACES?L"ID · Chủ sở hữu · Tên · Địa chỉ · Danh mục · Quyền":next==FRIENDS?L"Tài khoản · Trạng thái · Chiều lời mời":L"ID · Người gắn thẻ · Tên địa điểm · Địa chỉ";
    control(L"STATIC",heading,0,20,69,540,24,0); btn(REFRESH,L"Làm mới",575,57,120);
    rows=control(L"LISTBOX",L"",LBS_NOTIFY|WS_TABSTOP|WS_BORDER|WS_VSCROLL,20,96,675,145,0);
    if (next==PLACES) {
        name_box=entry(L"Tên địa điểm",20,250,200,0); address_box=entry(L"Địa chỉ",232,250,265,0);
        control(L"STATIC",L"Danh mục",0,513,250,175,22,0);
        categories=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,513,274,181,200,0);
        btn(ADD,L"Thêm",20,315,100); btn(EDIT,L"Lưu sửa đổi",130,315,135); btn(DEL,L"Xóa",275,315,100);
        control(L"STATIC",L"Chọn bạn bè để gắn thẻ",0,20,360,390,22,0);
        recipients=control(L"LISTBOX",L"",LBS_MULTIPLESEL|WS_TABSTOP|WS_BORDER|WS_VSCROLL,20,388,450,80,0);
        btn(TAG,L"Gắn thẻ",480,388,135);
    } else if (next==FRIENDS) {
        name_box=entry(L"Tài khoản bạn bè",20,259,310,0);
        btn(INVITE,L"Gửi lời mời",20,336,146); btn(ACCEPT,L"Chấp nhận",176,336,145); btn(REJECT,L"Từ chối",331,336,133); btn(UNFRIEND,L"Hủy kết bạn",474,336,160);
    }
    refresh();
}
static int selection(wchar_t *row) {
    LRESULT i=SendMessageW(rows,LB_GETCURSEL,0,0);
    return i!=LB_ERR && SendMessageW(rows,LB_GETTEXTLEN,i,0)<2048 && SendMessageW(rows,LB_GETTEXT,i,(LPARAM)row)!=LB_ERR;
}
static void select_record(void) {
    wchar_t row[2048]; if (!selection(row)) return;
    wchar_t *owner=wcschr(row,L';'); if (!owner) return; *owner++=0;
    if (active_page==FRIENDS) SetWindowTextW(name_box,row);
    if (active_page!=PLACES) return;
    wchar_t *name=wcschr(owner,L';'); if (!name) return; ++name;
    wchar_t *addr=wcschr(name,L';'); if (!addr) return; *addr++=0;
    wchar_t *cat=wcschr(addr,L';'); if (!cat) return; *cat++=0; cat[wcscspn(cat,L";")]=0;
    SetWindowTextW(name_box,name); SetWindowTextW(address_box,addr);
    SendMessageW(categories,CB_SETCURSEL,SendMessageW(categories,CB_FINDSTRINGEXACT,-1,(LPARAM)cat),0);
}
static void act(int id) {
    char a[256],b[256],cat[32],pid[32],reply[MAX_FRAME+1]; wchar_t row[2048];
    const char *args[6]={NULL,client.token}; int n=2;
    if (id==LOGIN || id==REGISTER) {
        if (!value(name_box,a,sizeof(a)) || !valid_user(a) || !value(address_box,b,sizeof(b)) || !valid_password(b)) goto invalid;
        if (!client.thread && !connect_server(host,port)) { SetWindowTextW(status,L"Không kết nối được Server."); return; }
        const char *auth[]={id==LOGIN?"LOGIN":"REGISTER",a,b}; int ok=exchange(3,auth,reply); SecureZeroMemory(b,sizeof(b)); if (!ok) return;
        if (id==REGISTER) { SetWindowTextW(status,L"Đăng ký thành công. Hãy đăng nhập."); return; }
        if (strncmp(reply,"OK|login|",9) || strlen(reply+9)!=32) goto invalid;
        strcpy(client.token,reply+9); page(PLACES); return;
    }
    if (id>=PLACES && id<=TAGS) { page(id); return; }
    if (id==LOGOUT) { args[0]="LOGOUT"; if (exchange(1,args,reply)) { client.token[0]=0; page(LOGIN); } return; }
    if (id==REFRESH) { refresh(); return; }
    if (id==EDIT || id==DEL || id==TAG) {
        if (!selection(row)) goto invalid;
        wchar_t *flag=wcsrchr(row,L';'); if (!flag || wcscmp(flag,L";OWN")) { SetWindowTextW(status,L"Chọn địa điểm do bạn sở hữu."); return; }
        row[wcscspn(row,L";")]=0;
        if (!WideCharToMultiByte(CP_UTF8,0,row,-1,pid,sizeof(pid),NULL,NULL)) goto invalid;
        args[n++]=pid;
    }
    if (id==DEL || id==UNFRIEND) if (MessageBoxW(gui_window,L"Xác nhận thao tác đã chọn?",L"Xác nhận",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return;
    if (id==ADD || id==EDIT) {
        if (!value(name_box,a,sizeof(a)) || !valid_text(a,240) || !value(address_box,b,sizeof(b)) || !valid_text(b,240) || !value(categories,cat,sizeof(cat))) goto invalid;
        args[0]=id==ADD?"PLACE_ADD":"PLACE_EDIT"; args[n++]=a; args[n++]=b; args[n++]=cat;
    } else if (id==DEL) args[0]="PLACE_DEL";
    else if (id>=INVITE && id<=UNFRIEND) {
        const char *commands[]={"FRIEND_REQ","FRIEND_ACCEPT","FRIEND_REJECT","UNFRIEND"};
        if (!value(name_box,a,sizeof(a)) || !valid_user(a)) goto invalid;
        args[0]=commands[id-INVITE]; args[n++]=a;
    } else if (id==TAG) {
        if (SendMessageW(recipients,LB_GETSELCOUNT,0,0)<=0) goto invalid;
        args[0]="PLACE_TAG"; args[n++]=a;
        for (int i=0;i<SendMessageW(recipients,LB_GETCOUNT,0,0);++i) {
            if (SendMessageW(recipients,LB_GETSEL,i,0)<=0) continue;
            SendMessageW(recipients,LB_GETTEXT,i,(LPARAM)row);
            if (!WideCharToMultiByte(CP_UTF8,0,row,-1,a,sizeof(a),NULL,NULL) || !exchange(n,args,reply)) return;
        }
        SetWindowTextW(status,L"Đã gắn thẻ."); return;
    }
    if (args[0] && exchange(n,args,reply)) { SetWindowTextW(status,L"Đã cập nhật."); refresh(); }
    return;
invalid: SetWindowTextW(status,L"Kiểm tra dữ liệu đã nhập và mục đang chọn.");
}
static LRESULT CALLBACK window_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_COMMAND:
        if ((HWND)lp==rows && HIWORD(wp)==LBN_SELCHANGE) select_record();
        else if (HIWORD(wp)==BN_CLICKED && LOWORD(wp)>=LOGIN && LOWORD(wp)<=TAG) act(LOWORD(wp));
        return 0;
    case WM_APP+1:
        EnterCriticalSection(&client.lock); SetWindowTextW(status,gui_notice); LeaveCriticalSection(&client.lock); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE prev,LPSTR cmd,int show) {
    (void)prev; (void)cmd;
    if (__argc>1 && !strcmp(__argv[1],"--probe")) return console_main(__argc,__argv);
    host=__argc>1?__argv[1]:"127.0.0.1"; port=__argc>2?__argv[2]:"5500";
    if (net_startup()) return 1;
    InitializeCriticalSection(&client.lock); client.sock=INVALID_SOCKET; client.event=CreateEventW(NULL,TRUE,FALSE,NULL);
    WNDCLASSW wc={0}; wc.lpfnWndProc=window_proc; wc.hInstance=instance; wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.lpszClassName=L"LocationApp";
    if (!client.event || !RegisterClassW(&wc)) return 1;
    window_font=CreateFontW(-18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    gui_window=CreateWindowW(wc.lpszClassName,L"Danh mục địa điểm",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,752,580,NULL,NULL,instance,NULL);
    if (!gui_window) return 1;
    page(LOGIN); ShowWindow(gui_window,show);
    MSG msg; while (GetMessageW(&msg,NULL,0,0)>0) if (!IsDialogMessageW(gui_window,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    if (client.sock!=INVALID_SOCKET) shutdown(client.sock,SD_BOTH);
    if (client.thread) { WaitForSingleObject(client.thread,INFINITE); CloseHandle(client.thread); }
    if (client.sock!=INVALID_SOCKET) closesocket(client.sock);
    CloseHandle(client.event); DeleteCriticalSection(&client.lock); DeleteObject(window_font); net_cleanup(); return 0;
}
