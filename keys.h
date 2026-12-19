struct KeyTarget { HWND h; RECT r; int id; };
KeyTarget keys[48];
int usedKeys, keyIndex=-1;
WNDPROC nativeButton;
LRESULT CALLBACK keyProc(HWND h,UINT m,WPARAM w,LPARAM l){
  if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_LBUTTONDBLCLK){
    POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};MapWindowPoints(h,win,&pt,1);
    return SendMessage(win,m,w,MAKELPARAM(pt.x,pt.y));
  }
  if(m==WM_SETCURSOR){SetCursor(LoadCursor(0,IDC_HAND));return TRUE;}
  if(m==WM_PAINT){ValidateRect(h,0);return 0;}
  if(m==WM_ERASEBKGND)return 1;
  if(m==WM_SETFOCUS || m==WM_KILLFOCUS){
    keyIndex=m==WM_SETFOCUS?GetDlgCtrlID(h)-3000:-1;
    refresh();
  }
  if(m==WM_KEYDOWN){
    if(w==VK_RETURN||w==VK_SPACE){
      if(!(l&(1L<<30)))SendMessage(win,WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(h),BN_CLICKED),(LPARAM)h);
      return 0;
    }
    return SendMessage(win,m,w,l);
  }
  if(m==WM_KEYUP || m==WM_CHAR)return 0;
  return CallWindowProc(nativeButton,h,m,w,l);
}
void buildKeys(){
  if(testing)return;
  int prev=usedKeys;usedKeys=0;
  auto add=[](int id,int x,int y,int w,int h,S label,bool side=false){
    int i=usedKeys++;
    auto &k=keys[i]; if(!side)x+=rail;
    RECT r{x,y,x+w,y+h};
    if(!k.h){
      k.h=CreateWindowEx(0,L"BUTTON",label,WS_CHILD|WS_TABSTOP|BS_PUSHBUTTON,x,y,w,h,win,(HMENU)(INT_PTR)(3000+i),app,0);
      if(!k.h)return;
      nativeButton=(WNDPROC)SetWindowLongPtr(k.h,GWLP_WNDPROC,(LONG_PTR)keyProc);
    }
    if(!EqualRect(&k.r,&r))SetWindowPos(k.h,0,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW);
    k.r=r;k.id=id;
    wchar_t old[320];GetWindowText(k.h,old,320);
    if(wcscmp(label,old))SetWindowText(k.h,label);
    if(!(GetWindowLong(k.h,GWL_STYLE)&WS_VISIBLE))ShowWindow(k.h,SW_SHOWNOACTIVATE);
  };
  if(tab<4){
    add(tab==3?23:9,640,14,156,36,tab==3?L"Personagens":L"Novo evento");
    add(11,497,14,129,36,modes18[p.sound]);
  }
  for(int i=0;i<9;i++)add(menuItems[i].id,10,menuY(i),rail-20,38,menuItems[i].caption,true);
  add(15,6,height-48,rail-12,44,L"Verificar atualizações",true);
  if(tab<3){
    for(int j=0;j<limit&&j+scroll<num;j++){
      int i=order[j+scroll],y=top+j*row;
      auto &e=p.e[i]; wchar_t label[320],off[96];formatOffsets(i,off,true);
      wsprintf(label,L"Editar %s. Horários %s. %s",e.name,e.times,e.on?off:L"Desligado");
      add(100+i*2,15,y+2,723,row-5,label);
      wsprintf(label,L"Aviso de %s %s. %s",e.name,e.on?L"ligado":L"desligado",e.on?L"Desativar":L"Ativar");
      add(101+i*2,744,y+9,52,36,label);
    }
    add(4,18,height-44,221,38,startup?L"Iniciar com o Windows ligado":L"Iniciar com o Windows desligado");
    add(5,703,height-42,40,33,L"Página anterior");add(6,750,height-42,40,33,L"Próxima página");
  }else if(tab==3 && names.n){
    int width=774/visibleCards();
    for(int i=0;i<visibleCards();i++)add(20+i,22+i*width,73,width,107,names.a[selected/3*3+i]);
    add(36,389,196,92,34,deathNotices&pvpNotice?L"Morte PvP ligada":L"Morte PvP desligada");
    add(37,487,196,139,34,deathNotices&logNotice?L"Mobs ligado":L"Mobs desligado");
    if(names.n>3){add(34,638,196,40,34,L"Anteriores");add(35,755,196,40,34,L"Próximos");}
    add(26,400,244,111,32,L"Atualizar");add(25,522,244,138,32,L"Nova sessão");
    add(24,671,244,124,32,deathNotices?L"Silenciar mortes":L"Ativar ambos");
    S views[]={L"Registros",L"Itens",L"Monstros",L"Por dia"};
    for(int i=0;i<4;i++)add(27+i,22+134*i,355,132,37,views[i]);
    add(33,22,height-41,162,31,L"Testar voz PvP");add(31,694,height-43,47,34,L"Subir");add(32,747,height-43,47,34,L"Descer");
  }
  if(keyIndex>=usedKeys)SetFocus(win);
  for(int i=usedKeys;i<prev;i++)ShowWindow(keys[i].h,SW_HIDE);
  if(keyIndex>=0&&keyIndex<usedKeys){
    RECT r=keys[keyIndex].r;InflateRect(&r,1,1);
    auto brush=CreateSolidBrush(col(gold));FrameRect(dc,&r,brush);InflateRect(&r,1,1);FrameRect(dc,&r,brush);DeleteObject(brush);
  }
  if(rail<162){
    for(int j=0;j<9;j++)if(keyIndex==(tab<4?2:0)+j||(keyIndex<0&&hover==menuItems[j].id)){
      int y=menuY(j);box(rail+2,y,176,38,0x354059,6);txt(rail+12,y+9,156,menuItems[j].caption,14,ink,1);break;
    }
  }
}
