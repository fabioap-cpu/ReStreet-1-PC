#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <dxgi1_2.h>
#include <shellapi.h>
#include <toml++/toml.hpp>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <array>
#include <algorithm>

namespace fs=std::filesystem;
namespace {
enum : int {Profile=101, Resolution, Display, Scale, Upscaler, Quality, Aniso, Sharpness, Interp, Vsync, Vrr, Overlay, Save, Play, Status};
HWND window=nullptr; HFONT font=nullptr,titleFont=nullptr; int dpi=96; bool populating=false;
fs::path directory; toml::table document;
struct Values { int resolution=0,display=1,scale=3,upscaler=0,quality=1,aniso=3,sharpness=30; bool interp=false,vsync=true,vrr=false,overlay=true; } values;
const wchar_t* profiles[]={L"Personalizado",L"Desempenho",L"Equilibrado",L"Qualidade"};
const wchar_t* resolutions[]={L"Resolução do ambiente de trabalho",L"1280 x 720",L"1920 x 1080",L"2560 x 1440",L"3840 x 2160"};
const uint32_t widths[]={0,1280,1920,2560,3840},heights[]={0,720,1080,1440,2160};
const wchar_t* displays[]={L"Ecrã inteiro",L"Janela sem bordas",L"Janela"};
const char* displayKeys[]={"fullscreen","borderless","windowed"};
const wchar_t* scales[]={L"50% — mais leve",L"67%",L"75%",L"100% — resolução nativa",L"150%",L"200%"};
const uint32_t scaleValues[]={50,67,75,100,150,200};
const wchar_t* upscalers[]={L"Desativado",L"AMD FSR",L"NVIDIA DLSS (RTX)",L"Intel XeSS"};
const char* upscaleKeys[]={"off","fsr","dlss","xess"};
const wchar_t* qualities[]={L"Nativo / antialiasing",L"Qualidade",L"Equilibrado",L"Desempenho"};
const char* qualityKeys[]={"native","quality","balanced","performance"};
const wchar_t* anisos[]={L"Como no jogo original",L"2x",L"4x",L"8x",L"16x"};
const uint32_t anisoValues[]={0,2,4,8,16};
int px(int n){return MulDiv(n,dpi,96);}
HWND Control(int id){return GetDlgItem(window,id);}
int Selected(int id){return int(SendMessageW(Control(id),CB_GETCURSEL,0,0));}
void Select(int id,int item){SendMessageW(Control(id),CB_SETCURSEL,item,0);}
bool Checked(int id){return SendMessageW(Control(id),BM_GETCHECK,0,0)==BST_CHECKED;}
void Check(int id,bool on){SendMessageW(Control(id),BM_SETCHECK,on?BST_CHECKED:BST_UNCHECKED,0);}
HWND Make(const wchar_t* type,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id=0){
 HWND c=CreateWindowExW(type==std::wstring(L"COMBOBOX")||type==std::wstring(L"EDIT")?WS_EX_CLIENTEDGE:0,type,text,WS_CHILD|WS_VISIBLE|style,px(x),px(y),px(w),px(h),window,reinterpret_cast<HMENU>(intptr_t(id)),GetModuleHandleW(nullptr),nullptr);
 SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE); return c;
}
void Label(const wchar_t* text,int x,int y,int w=270){Make(L"STATIC",text,0,x,y,w,22);}
template<size_t N> void Combo(int id,const wchar_t* const (&items)[N],int x,int y,int w){
 Make(L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,x,y,w,220,id);
 for(auto item:items)SendMessageW(Control(id),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(item));
}
template<class T,size_t N> int Index(const T(&items)[N],const T& key,int fallback){for(size_t i=0;i<N;++i)if(items[i]==key)return int(i);return fallback;}
template<size_t N> int StringIndex(const char*const(&items)[N],const std::string& key,int fallback){for(size_t i=0;i<N;++i)if(key==items[i])return int(i);return fallback;}
void Load(){
 try{document=toml::parse_file((directory/L"settings.toml").string());}catch(const toml::parse_error&){document={};}
 auto& t=document;
 values.display=StringIndex(displayKeys,t["display_mode"].value_or(std::string("borderless")),1);
 uint32_t w=t["width"].value_or(0u),h=t["height"].value_or(0u); values.resolution=0;
 for(int i=1;i<5;++i)if(widths[i]==w&&heights[i]==h)values.resolution=i;
 values.scale=Index(scaleValues,t["render_percent"].value_or(100u),3);
 values.upscaler=StringIndex(upscaleKeys,t["upscaler"].value_or(std::string("off")),0);
 values.quality=StringIndex(qualityKeys,t["upscaler_mode"].value_or(std::string("quality")),1);
 values.aniso=Index(anisoValues,t["anisotropic_filtering"].value_or(8u),3);
 values.sharpness=int(std::clamp(t["upscaler_sharpness"].value_or(30),0,100));
 values.interp=false;values.vsync=t["vsync"].value_or(true);values.vrr=t["vrr"].value_or(false);values.overlay=t["performance_overlay"].value_or(true);
}
void Preset(int p){
 if(p==1){values.scale=2;values.aniso=1;values.interp=false;values.vsync=true;values.vrr=false;values.upscaler=0;}
 if(p==2){values.scale=3;values.aniso=3;values.interp=false;values.vsync=true;values.vrr=false;values.upscaler=0;}
 if(p==3){values.scale=4;values.aniso=4;values.interp=false;values.vsync=true;values.vrr=false;values.upscaler=0;}
}
bool GameRunning(){
 HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snapshot==INVALID_HANDLE_VALUE)return false;
 PROCESSENTRY32W e{sizeof(e)};bool found=false;
 for(BOOL ok=Process32FirstW(snapshot,&e);ok;ok=Process32NextW(snapshot,&e)){
  if(_wcsicmp(e.szExeFile,L"FIFAStreet.exe"))continue;
  HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,e.th32ProcessID);if(!p)continue;
  wchar_t path[32768];DWORD n=32768;if(QueryFullProcessImageNameW(p,0,path,&n)&&_wcsicmp(path,(directory/L"FIFAStreet.exe").c_str())==0)found=true;CloseHandle(p);if(found)break;
 }
 CloseHandle(snapshot);return found;
}
bool Nvidia(){IDXGIFactory1* factory=nullptr;if(FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))return false;bool found=false;IDXGIAdapter1* adapter=nullptr;for(UINT i=0;factory->EnumAdapters1(i,&adapter)==S_OK;++i){DXGI_ADAPTER_DESC1 d{};adapter->GetDesc1(&d);found|=d.VendorId==0x10de;adapter->Release();}factory->Release();return found;}
void Refresh(){
 bool running=GameRunning();EnableWindow(Control(Save),!running);EnableWindow(Control(Play),!running);
 SetWindowTextW(Control(Status),running?L"O jogo está aberto. Fecha-o para guardar e aplicar as opções.":L"As opções são aplicadas no próximo arranque. F1 abre esta janela; F10 mostra os FPS.");
 EnableWindow(Control(Scale),Selected(Upscaler)==0);EnableWindow(Control(Quality),Selected(Upscaler)!=0);EnableWindow(Control(Sharpness),Selected(Upscaler)!=0);
}
void Populate(){populating=true;Select(Resolution,values.resolution);Select(Display,values.display);Select(Scale,values.scale);Select(Upscaler,values.upscaler);Select(Quality,values.quality);Select(Aniso,values.aniso);SetDlgItemInt(window,Sharpness,values.sharpness,FALSE);Check(Vsync,values.vsync);Check(Vrr,values.vrr);Check(Overlay,values.overlay);populating=false;Refresh();}
bool Gather(){
 values.resolution=Selected(Resolution);values.display=Selected(Display);values.scale=Selected(Scale);values.upscaler=Selected(Upscaler);values.quality=Selected(Quality);values.aniso=Selected(Aniso);
 BOOL number=FALSE;UINT sharp=GetDlgItemInt(window,Sharpness,&number,FALSE);if(!number||sharp>100){MessageBoxW(window,L"A nitidez deve estar entre 0 e 100.",L"Opção inválida",MB_ICONWARNING);return false;}values.sharpness=int(sharp);
 values.interp=false;values.vsync=Checked(Vsync);values.vrr=Checked(Vrr);values.overlay=Checked(Overlay);
 if(values.upscaler==2&&!Nvidia()){MessageBoxW(window,L"DLSS requer uma placa NVIDIA RTX. Nesta máquina, escolhe FSR, XeSS ou Desativado.",L"DLSS indisponível",MB_ICONINFORMATION);return false;}
 if(values.resolution<0||values.display<0||values.scale<0||values.upscaler<0||values.quality<0||values.aniso<0)return false;
 return true;
}
bool Write(){
 auto t=document;
 t.insert_or_assign("display_mode",displayKeys[values.display]);t.insert_or_assign("width",int64_t(widths[values.resolution]));t.insert_or_assign("height",int64_t(heights[values.resolution]));
 t.insert_or_assign("render_percent",int64_t(scaleValues[values.scale]));t.insert_or_assign("fps_cap",int64_t(60));t.insert_or_assign("frame_interpolation",false);
 t.insert_or_assign("vsync",values.vsync);t.insert_or_assign("vrr",values.vrr);t.insert_or_assign("anisotropic_filtering",int64_t(anisoValues[values.aniso]));
 t.insert_or_assign("upscaler",upscaleKeys[values.upscaler]);t.insert_or_assign("upscaler_mode",qualityKeys[values.quality]);t.insert_or_assign("upscaler_sharpness",int64_t(values.sharpness));
 t.insert_or_assign("performance_overlay",values.overlay);t.insert_or_assign("keyboard",false);t.insert_or_assign("mouse",false);
 auto temp=directory/L"settings.toml.tmp";std::ofstream f(temp,std::ios::trunc);f<<t<<"\n";f.close();
 if(!f||!MoveFileExW(temp.c_str(),(directory/L"settings.toml").c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){MessageBoxW(window,L"Não foi possível guardar as opções.",L"FIFA Street",MB_ICONERROR);return false;}
 document=std::move(t);return true;
}
bool Start(){
 auto exe=directory/L"FIFAStreet.exe";std::wstring command=L"\""+exe.wstring()+L"\"";STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,directory.c_str(),&si,&pi)){MessageBoxW(window,L"Não foi possível iniciar FIFAStreet.exe.",L"FIFA Street",MB_ICONERROR);return false;}CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
void BuildWindow(){
 font=CreateFontW(-px(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");titleFont=CreateFontW(-px(29),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 HWND title=Make(L"STATIC",L"FIFA STREET  /  PC",0,26,22,650,40);SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
 Label(L"Opções gráficas",26,68,650);Label(L"Perfil",26,108);Combo(Profile,profiles,26,132,650);
 Label(L"Resolução de saída",26,180);Combo(Resolution,resolutions,26,204,310);Label(L"Modo de apresentação",366,180);Combo(Display,displays,366,204,310);
 Label(L"Escala de renderização",26,250);Combo(Scale,scales,26,274,310);Label(L"Filtragem anisotrópica",366,250);Combo(Aniso,anisos,366,274,310);
 Label(L"Antialiasing / upscaling",26,320);Combo(Upscaler,upscalers,26,344,310);Label(L"Modo do upscaler",366,320);Combo(Quality,qualities,366,344,310);
 Label(L"Nitidez (0–100)",26,390);Make(L"EDIT",L"30",WS_TABSTOP|ES_NUMBER,190,386,80,28,Sharpness);
 Label(L"Ritmo original: 60 FPS, sem interpolação de frames.",26,433,650);
 Make(L"BUTTON",L"V-Sync",WS_TABSTOP|BS_AUTOCHECKBOX,26,468,120,25,Vsync);Make(L"BUTTON",L"VRR / FreeSync / G-SYNC",WS_TABSTOP|BS_AUTOCHECKBOX,185,468,310,25,Vrr);
 Make(L"BUTTON",L"Mostrar FPS e tempo por frame",WS_TABSTOP|BS_AUTOCHECKBOX,26,503,650,25,Overlay);
 Label(L"A resolução e a qualidade gráfica não alteram o limite original de 60 FPS.",26,546,650);
 Make(L"STATIC",L"",0,26,582,650,42,Status);
 Make(L"BUTTON",L"Guardar",WS_TABSTOP|BS_PUSHBUTTON,376,640,130,38,Save);Make(L"BUTTON",L"Guardar e jogar",WS_TABSTOP|BS_DEFPUSHBUTTON,522,640,154,38,Play);
 Select(Profile,0);Populate();SetTimer(window,1,700,nullptr);
}
LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_CREATE:window=h;BuildWindow();return 0;
 case WM_TIMER:Refresh();return 0;
 case WM_COMMAND:{int id=LOWORD(wp),code=HIWORD(wp);
  if(id==Profile&&code==CBN_SELCHANGE){Preset(Selected(Profile));Populate();return 0;}
  if(!populating&&(code==CBN_SELCHANGE||code==BN_CLICKED)&&id>=Resolution&&id<=Overlay){Select(Profile,0);Refresh();}
  if((id==Save||id==Play)&&code==BN_CLICKED){if(GameRunning()||!Gather()||!Write())return 0;if(id==Play){if(Start())DestroyWindow(h);}else SetWindowTextW(Control(Status),L"Opções guardadas. Serão usadas no próximo arranque.");return 0;}
  break;}
 case WM_CTLCOLORSTATIC:SetBkMode(reinterpret_cast<HDC>(wp),TRANSPARENT);return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
 case WM_DESTROY:DeleteObject(font);DeleteObject(titleFont);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);dpi=int(GetDpiForSystem());
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);directory=fs::path(path).parent_path();Load();
 int count=0;wchar_t** args=CommandLineToArgvW(GetCommandLineW(),&count);bool write=false;int preset=0;
 for(int i=1;i<count;++i){if(!wcscmp(args[i],L"--write"))write=true;else if(!wcscmp(args[i],L"--preset")&&i+1<count){std::wstring v=args[++i];preset=v==L"performance"?1:v==L"balanced"?2:v==L"quality"?3:0;}}
 LocalFree(args);if(write){if(GameRunning())return 2;Preset(preset);return Write()?0:1;}
 INITCOMMONCONTROLSEX init{sizeof(init),ICC_STANDARD_CLASSES};InitCommonControlsEx(&init);
 WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=WndProc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);wc.lpszClassName=L"FIFAStreetGraphicsOptions";RegisterClassExW(&wc);
 RECT rect{0,0,px(704),px(704)};AdjustWindowRectEx(&rect,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE,0);
 HWND h=CreateWindowExW(0,wc.lpszClassName,L"FIFA Street — Opções gráficas",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);if(!h)return 1;
 ShowWindow(h,SW_SHOWNORMAL);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(h,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}return int(msg.wParam);
}