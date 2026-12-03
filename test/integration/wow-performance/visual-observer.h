/* Diagnostic observer: capture actual client pixels, never request WM_PRINT,
 * UpdateWindow or redraw. Fixed observation tail avoids early stable-frame
 * false positives while the guest is still creating/painting controls. */
static unsigned visual_run;
static unsigned child_count, visible_children;
static void visual_geometry(HWND w,const char *directory) {
 RECT client,window;POINT a={0},b;HDC src,dc;HBITMAP bm;HGDIOBJ old;void *bits;BITMAPINFO info={0};BITMAPFILEHEADER file={0};FILE *out=NULL;char path[2*MAX_PATH];LONG width,height;
 typedef UINT (WINAPI *dpi_fn)(HWND);dpi_fn dpi=(dpi_fn)GetProcAddress(GetModuleHandleA("user32.dll"),"GetDpiForWindow");
 GetClientRect(w,&client);GetWindowRect(w,&window);b.x=client.right;b.y=client.bottom;ClientToScreen(w,&a);ClientToScreen(w,&b);
 printf("GEOMETRY client=%ld,%ld origin=%ld,%ld endpoint=%ld,%ld window=%ld,%ld,%ld,%ld dpi=%u\n",client.right,client.bottom,a.x,a.y,b.x,b.y,window.left,window.top,window.right,window.bottom,dpi?dpi(w):0);
 width=window.right-window.left;height=window.bottom-window.top;if(width<=0||height<=0||width>2048||height>2048)return;
 src=GetDC(NULL);dc=CreateCompatibleDC(src);info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
 bm=CreateDIBSection(src,&info,DIB_RGB_COLORS,&bits,NULL,0);if(!src||!dc||!bm)ExitProcess(92);old=SelectObject(dc,bm);
 if(BitBlt(dc,0,0,width,height,src,window.left,window.top,SRCCOPY)) {
  GdiFlush();sprintf_s(path,sizeof(path),"%s\\full-window.bmp",directory);file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info.bmiHeader);file.bfSize=file.bfOffBits+width*height*4;
  if(!fopen_s(&out,path,"wb")){fwrite(&file,sizeof(file),1,out);fwrite(&info.bmiHeader,sizeof(info.bmiHeader),1,out);fwrite(bits,width*height*4,1,out);fclose(out);}
 }
 SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);ReleaseDC(NULL,src);
}
static BOOL CALLBACK visual_child(HWND w,LPARAM detail) {
 WCHAR cls[80];RECT r;child_count++;if(IsWindowVisible(w))visible_children++;
 if(detail){WCHAR text[128]={0};RECT dirty={0};GetClassNameW(w,cls,80);GetWindowRect(w,&r);GetWindowTextW(w,text,128);printf("CONTROL id=%d class=%ls visible=%u rect=%ld,%ld,%ld,%ld style=%08lx exstyle=%08lx dirty=%u text=%ls\n",GetDlgCtrlID(w),cls,IsWindowVisible(w),r.left,r.top,r.right,r.bottom,GetWindowLongW(w,GWL_STYLE),GetWindowLongW(w,GWL_EXSTYLE),GetUpdateRect(w,&dirty,FALSE),text);}
 return TRUE;
}
static void visual_observe(HWND w,DWORD tid,ULONGLONG opened) {
 char directory[MAX_PATH],path[2*MAX_PATH];RECT r;HDC src,dc;HBITMAP bm;HGDIOBJ old;DWORD *pixels,*prior;BOOL screen=GetEnvironmentVariableA("RESEARCH_VISIBLE",NULL,0)!=0;POINT origin={0};
 BITMAPINFO info={0};ULONGLONG begin,last_change=0,stamp,last_cpu=0;unsigned frame=0,last_count=0,last_visible=0;DWORD bytes;BOOL first=TRUE;
 if(!GetEnvironmentVariableA("RESEARCH_FRAMES",directory,sizeof(directory)))return;
 if(GetEnvironmentVariableA("RESEARCH_NO_CAPTURE",NULL,0)){
  begin=GetTickCount64();
  do {ULONGLONG cpu=0;Sleep(500);game_thread_cpu_time(tid,&cpu);printf("NO_CAPTURE_CPU elapsed=%llu thread_ms=%llu\n",GetTickCount64()-opened,cpu);research_snapshot(owner_pid,tid,"visual");}while(GetTickCount64()-begin<15000);
  return;
 }
 if(!GetClientRect(w,&r)||r.right<=0||r.bottom<=0||r.right>2048||r.bottom>2048)return;
 src=GetDC(screen?NULL:w);dc=CreateCompatibleDC(src);info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=r.right;info.bmiHeader.biHeight=-r.bottom;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
 bm=CreateDIBSection(src,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0);bytes=r.right*r.bottom*4;prior=calloc(1,bytes);
 if(!src||!dc||!bm||!prior){puts("VISUAL_ERROR allocation");ExitProcess(92);}
 old=SelectObject(dc,bm);begin=GetTickCount64();++visual_run;
 do {
  LARGE_INTEGER q0,q1,hz;DWORD changed=0,hash=2166136261u;GUITHREADINFO gui={sizeof(gui)};RECT caret={0};BOOL mask=FALSE;
  QueryPerformanceCounter(&q0);
  RECT current;GetClientRect(w,&current);if(current.right!=r.right||current.bottom!=r.bottom){printf("VISUAL_ERROR resized old=%ld,%ld new=%ld,%ld\n",r.right,r.bottom,current.right,current.bottom);break;}
  if(screen){origin.x=origin.y=0;ClientToScreen(w,&origin);}
  if(!BitBlt(dc,0,0,r.right,r.bottom,src,origin.x,origin.y,SRCCOPY)){puts("VISUAL_ERROR capture");break;}GdiFlush();
  if(GetGUIThreadInfo(tid,&gui)&&gui.hwndCaret&&(gui.hwndCaret==w||IsChild(w,gui.hwndCaret))) {caret=gui.rcCaret;MapWindowPoints(gui.hwndCaret,w,(POINT*)&caret,2);mask=TRUE;}
  for(LONG y=0;y<r.bottom;y++)for(LONG x=0;x<r.right;x++) {
   DWORD at=y*r.right+x,value=pixels[at]&0xffffffu;
   if(mask && x>=caret.left-1 && x<=caret.right+1 && y>=caret.top && y<=caret.bottom)value=0;
   if(value!=prior[at])changed++;prior[at]=value;hash=(hash^value)*16777619u;
  }
  child_count=visible_children=0;EnumChildWindows(w,visual_child,0);stamp=GetTickCount64();
  if(first||changed||child_count!=last_count||visible_children!=last_visible) {
   BITMAPFILEHEADER file={0};FILE *out=NULL;
   sprintf_s(path,sizeof(path),"%s\\r%u-f%04u-t%llu.bmp",directory,visual_run,frame,stamp-opened);
   file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info.bmiHeader);file.bfSize=file.bfOffBits+bytes;
   if(!fopen_s(&out,path,"wb")){fwrite(&file,sizeof(file),1,out);fwrite(&info.bmiHeader,sizeof(info.bmiHeader),1,out);fwrite(pixels,bytes,1,out);fclose(out);}else puts("VISUAL_ERROR write");
   last_change=stamp-opened;
   printf("VISUAL run=%u frame=%u elapsed=%llu changed=%lu hash=%08lx children=%u visible=%u caret=%u file=%s\n",visual_run,frame,stamp-opened,changed,hash,child_count,visible_children,mask,path);
  }
  if(stamp-last_cpu>=500){ULONGLONG cpu=0;game_thread_cpu_time(tid,&cpu);printf("VISUAL_CPU elapsed=%llu thread_ms=%llu\n",stamp-opened,cpu);research_snapshot(owner_pid,tid,"visual");last_cpu=stamp;}
  QueryPerformanceCounter(&q1);QueryPerformanceFrequency(&hz);
  printf("CAPTURE frame=%u elapsed=%llu us=%llu\n",frame,stamp-opened,(q1.QuadPart-q0.QuadPart)*1000000/hz.QuadPart);
  first=FALSE;last_count=child_count;last_visible=visible_children;frame++;Sleep(25);
 }while(GetTickCount64()-begin<15000);
 child_count=visible_children=0;EnumChildWindows(w,visual_child,1);
 if(screen && GetEnvironmentVariableA("RESEARCH_GEOMETRY",NULL,0))visual_geometry(w,directory);
 printf("VISUAL_END run=%u elapsed=%llu last_change=%llu children=%u visible=%u frames=%u\n",visual_run,GetTickCount64()-opened,last_change,child_count,visible_children,frame);
 SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);ReleaseDC(screen?NULL:w,src);free(prior);
}
