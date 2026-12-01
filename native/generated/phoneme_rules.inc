// Generated from SDE. Only buffer safety, cancellation and configurable pauses differ.
bool magk(wchar_t c)
{return ((c==L'я') || (c==L'ё') || (c==L'ю') || (c==L'и') || (c==L'е') || (c==L'ь'));}



int sogl1(int k)
{
 int j;
 int fl1;
 if(magk(s[i+1]))
 {
  for(j=0;j<2;j++) cop(k+4);
  cop(k+5);
  fl1=1;
 }
 else
 {
  fl1=0;
  for(j=0;j<2;j++) cop(k);
  if((s[i+1]!=L'а') && (s[i+1]!=L'о') && (s[i+1]!=L'у')) cop(k+1);
  if(s[i+1]==L'а') cop(k+2);
  if((s[i+1]==L'о') || (s[i+1]==L'у')) cop(k+3);
 }
 return fl1;
}

int sogl2(int k)
{
 int fl1;
 if(magk(s[i+1]))
 {
  cop(k+3);
  fl1=1;
 }
 else
 {
  fl1=0;
  if((s[i+1]!=L'а') && (s[i+1]!=L'о') && (s[i+1]!=L'у')) cop(k);
  if(s[i+1]==L'а') cop(k+1);
  if((s[i+1]==L'о') || (s[i+1]==L'у')) cop(k+2);
 }
 return fl1;
}

int sogl3(int k, int l)
{
 if(l>4) l=4;
 int fl1, j;
 if(magk(s[i+1]))
 {
  for(j=0;j<l;j++) cop(k+1);
  fl1=1;
 }
 else
 {
  fl1=0;
  for(j=0;j<l;j++) cop(k);
 }
 return fl1;
}

int fon2(int i)
{
 int fl=0;
 switch(s[i])
 {
  case L'г':
  case L'к':
  case L'х':
   if(magk(s[i+1])) fl=1;
   return fl+6;
  case L'й': return 7;
  case L'л':
   if(magk(s[i+1])) fl=1;
   return fl+9;
  case L'м':
  case L'б':
  case L'п':
  case L'в':
  case L'ф':
   if(magk(s[i+1])) fl=1;
   return fl+12;
  case L'ж':
  case L'ш':
  case L'ц':
   return 15;
  case L'ч':
  case L'щ':
   return 16;
  case L'н':
  case L'д':
  case L'т':
  case L'з':
  case L'с':
  case L'р':
   if(magk(s[i+1])) fl=1;
   return fl+15;
  default:
   return 0;
 }
}

void glas1(int k)
{
 int j, l;
 switch(fl1)
 {
  case 0: cop(k); break;
  case 30: cop(k+6); break;
  case 40: cop(k+9); break;
  case 10: cop(k+12); break;
  case 20:
  case 22: cop(k+15); break;
 }
 cop(k+1);
 cop(k+2);
 j=fon2(i+1); 
 if((j-1)%3) cop (k+3);
 else cop(k+4);
 if(j!=0) cop(k+j);
}

void glas2(int k)
{
 int j,l;
 switch(fl1)
 {
  case 0:
  case 1:
   cop(_y);
   cop(_y+1);
   cop(k+2);
   break;
  case 30: cop(k+2); break;
  case 40: cop(k+3); break;
  case 10: cop(k+4); break;
  case 20:
  case 21:
   cop(k+5);
   break;
 }
 cop(k);
 cop(k+1);
 j=fon2(i+1); 
 if((j-1)%3) cop ((k-_ya)*17/6+3);
 else cop((k-_ya)*17/6+4);
 if(j!=0) cop((k-_ya)*17/6+j);
}

void tish() { silence((s[i] == L',' || s[i] == L';' || s[i] == L':') ? commaPause : dotPause); }

void ttw(wchar_t *t, int length)
{
 pcm.clear(); dop3=0;
 std::vector<int> bum1(length+2), bum2(length+2); int bum=0;
 for(i=0;i<length/2;i++) bum2[i]=0;
 for(i=length-1;i>=0;i--)
 {
  if(t[i]==L'.' || t[i]==L';' || t[i]==L':' || t[i]==L'!') {bum2[bum]=1; continue;}
  if(t[i]==L',') {bum2[bum]=2; continue;}
  if(t[i]==L'?') {bum2[bum]=5; continue;}
  if(bum2[bum]>0 && (t[i]==L' ' || _Let(t[i]) || i==0)) bum1[bum++]=i;
  if(_Let(t[i])) i++;
 }
 --bum;
 dop=dop1;
 fl1 =0;
 s=t;
 int j=0;
 int _a=j; j+=17;
 int _o=j; j+=17;
 int _u=j; j+=17;
 int __y=j; j+=17;
 int __e=j; j+=17;
 int _ya=j; j+=6;
 this->_ya=_ya;
 int _yo=j; j+=6;
 int _yu=j; j+=6;
 int _i=j; j+=17;
 int _e=j; j+=15;
 int _m=j; j+=2;
 int _b=j; j+=6;
 int _p=j; j+=4;
 int _v=j; j+=2;
 int _f=j; j+=2;
 int _n=j; j+=2;
 int _d=j; j+=6;
 int _t=j; j+=4;
 int _j=j; ++j;
 int _sh=j; ++j;
 int _z=j; j+=2;
 int _s=j; j+=2;
 int _r=j; j+=2;
 int _c=j; ++j;
 int _ch=j; ++j;
 int _shh=j; ++j;
 int _g=j; j+=6;
 int _k=j; j+=4;
 int _h=j; j+=4;
 int _y=j; j+=2;
 this->_y=_y;
 int _l=j; j+=2;

 for(i=0;i<length;i++)
 {
  if (cancelled()) return;
  if(_Let(t[i])) {dop=dop1; dop3=0;}
  if(bum>=0)
  {
   if(i==bum1[bum])
   {
    if(bum2[bum]==1 || bum2[bum]==3 || bum2[bum]==4 || bum2[bum]==6 ) dop=dop1*3;
    if(bum2[bum]==2) dop=0;
    if(bum2[bum]==5) {dop=0; dop3=dop1*2;}
    --bum;
   }
  }
  switch(s[i])
  {
   case L'б': fl1=sogl1(_b)+10;break;
   case L'д': fl1=sogl1(_d)+20;break;
   case L'г': fl1=sogl1(_g)+30;break;
   case L'т':
    silence(dlpaus);
    fl1=sogl2(_t)+20;
    break;
   case L'п':
    silence(dlpaus);
    fl1=sogl2(_p)+10;
    break;
   case L'к':
    silence(dlpaus*2/3);
    fl1=sogl2(_k)+30;
    break;
   case L'х': fl1=sogl2(_h)+30;break;
   case L'м': fl1=sogl3(_m, 3)+10;break;
   case L'н': fl1=sogl3(_n, 3)+20;break;
   case L'л': fl1=sogl3(_l, 3)+40;break;
   case L'в': fl1=sogl3(_v, 1)+10;break;
   case L'ф': fl1=sogl3(_f, 1)+10;break;
   case L'з': fl1=sogl3(_z, 1)+20;break;
   case L'с': fl1=sogl3(_s, 1)+20;break;
   case L'р': fl1=sogl3(_r, 1)+20;break;
   case L'ж': cop(_j); fl1=22;break;
   case L'ш': cop(_sh); fl1=22;break;
   case L'ц':
    silence(dlpaus);
    cop(_c);
    fl1=22;
    break;
   case L'ч':
    silence(dlpaus);
    cop(_ch);
    fl1=23;
    break;
   case L'щ': cop(_shh); fl1=23;break;
   case L'й':
    cop(_y);
    cop(_y+1);
    fl1=33;
    break;
   case L'ъ': fl1=0;break;
   case L'ь': fl1=1;break;
   case L' ':
    silence(wordPause);
    fl1=0;
    break;
   case L'а':
    if((fl1!=23) && (fl1!=33)) glas1(_a);
    else
    {
     if(fl1==33) fl1=30;
     else fl1=21;
     glas2(_ya);
    }
    fl1=0;
    break;
   case L'о':
    if(i>0 && (s[i-1]==L'ь' || s[i-1]==L'ъ')) {cop(_y);cop(_y+1);}
    if((fl1!=23) && (fl1!=33)) glas1(_o);
    else
    {
     if(fl1==33) fl1=30;
     else fl1=21;
     glas2(_yo);
    }
    fl1=0;
    break;
   case L'у':
    if((fl1!=23) && (fl1!=31)) glas1(_u);
    else
    {
     if(fl1==33) fl1=30;
     else fl1=21;
     glas2(_yu);
    }
    fl1=0;
    break;
   case L'ы': glas1(__y); fl1=0;break;
   case L'э': glas1(__e); fl1=0;break;
   case L'я':
    if(fl1==33) fl1=31;
    if(fl1!=22) glas2(_ya);
    else
    {
     fl1=20;
     glas1(_a);
    }
    fl1=0;
    break;
   case L'ё':
    if(fl1==33) fl1=31;
    if(fl1!=22)  glas2(_yo);
    else
    {
     fl1=20;
     glas1(_o);
    }
    fl1=0;
    break;
   case L'ю': glas2(_yu);break;
   case L'и':
    if(fl1==22)
    {
     fl1=20;
     glas1(__y);
    }
    else
    {
     switch(fl1)
     {
      case 1:
       cop(_y);
       cop(_y+1);
       cop(_i+5);
       break;
      case 0: cop(_i); break;
      case 30: cop(_i+5); break;
      case 40: cop(_i+8); break;
      case 10: cop(_i+11); break;
      case 20: cop(_i+14); break;
     }
     cop(_i+1);
     cop(_i+2);
     j=fon2(i+1); 
     if((((j-1)%3)==0) || (j==0)) cop (_i+3);
     else cop(_i+4);
     if(j!=0) cop(_i+j);
     else cop(_i+3);
    }
    fl1=0;
    break;
   case L'е':
    if(fl1==22)
    {
     fl1=20;
     glas1(__e);
    }
    else
    {
     switch(fl1)
     {
      case 0:
      case 1:
       cop(_y);
       cop(_y+1);
       cop(_e+3);
       break;
      case 30: cop(_e+3); break;
      case 40: cop(_e+6); break;
      case 10: cop(_e+9); break;
      case 20: cop(_e+12); break;
     }
          cop(_e);
     cop(_e+1);
     cop(_e+2);
     j=fon2(i+1); 
     if(j!=0) cop(_e+j-2);
     else cop(_e+2);
    }
    fl1=0;
    break;
   case L'.':
   case L'!':
   case L'?':
   case L',':
   case L';':
   case L':':
    tish();
    break;
  }
 }
}

