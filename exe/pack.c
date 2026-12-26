// pack.c: packs a text file. "pack FILE OUT.h NOTES" writes NOTES followed by FILE as C,
// "pack FILE search SECONDS NOTES SEED" looks for better settings.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
static unsigned masks_[24],count_=11;static float START=.3f,SURE=.35f,LEARN=.02f,FIRST=1.6f,LIMIT=30;
#define MASKS
#define masks masks_
static unsigned char packed[1<<20];static int used;
#define EMIT(b) packed[used++]=(b)
#define PACK
#define MODELS count_
#include "unpack.h"
static unsigned char text[1<<20],room[(1<<20)+8];static int size;
static double cost(void){
  static Coder zero;Coder c=zero;double bits=0;used=0;c.out=room+8;
  memset(slots,0,sizeof slots[0]*count_);memset(room,0,sizeof room);
  unpack(&c,size,text,&bits);
  for(int i=0;i<4;i++)EMIT(c.hi>>24),c.hi<<=8;
  while(used&&!packed[used-1])used--;   // zeros at the end come for free
  return bits/8;}
static void show(FILE*o){
  fprintf(o,"static const unsigned char masks[]={");for(unsigned i=0;i<count_;i++)fprintf(o,"%s%u",i?",":"",masks_[i]);
  fprintf(o,"};\n#define MASKS\n#define START %.4ff\n#define SURE %.4ff\n#define LEARN %.5ff\n#define FIRST %.4ff\n#define LIMIT %.0f\n",START,SURE,LEARN,FIRST,LIMIT);}
static void load(const char*f){
  FILE*o=fopen(f,"r");char l[999];if(!o)return;
  while(fgets(l,999,o)){float v;char n[20];char*p=strchr(l,'{');
    if(p){count_=0;for(p++;;p++){masks_[count_++]=strtoul(p,&p,10);if(*p!=',')break;}}
    else if(sscanf(l,"#define %19s %f",n,&v)==2){if(!strcmp(n,"START"))START=v;if(!strcmp(n,"SURE"))SURE=v;if(!strcmp(n,"LEARN"))LEARN=v;if(!strcmp(n,"FIRST"))FIRST=v;if(!strcmp(n,"LIMIT"))LIMIT=v;}}
  fclose(o);}
// Names: tunnel.tpl is the text with gaps for them, and says which names must differ.
static int gaps,places;static unsigned char *name,*clash;static unsigned short*body;static int before;
static void fill(void){
  int o=before;
  for(int i=0;i<places;i++)
    if(body[i])text[o++]=body[i];
    else{int c=name[body[++i]-0xE000];if(c<128)text[o++]=c;else text[o++]=97+(c-128)/8,text[o++]=97+(c-128)%8;}
  size=o;}
static int rename_all(char**v){ // "pack names SECONDS NOTES SEED OUT"
  static unsigned char all[1<<20];
  FILE*f=fopen(v[3],"rb");before=fread(text,1,99999,f);fclose(f);
  f=fopen("tunnel.tpl","rb");fread(all,1,sizeof all,f);fclose(f);
  gaps=((int*)all)[0];places=((int*)all)[1];name=all+8;clash=name+gaps;body=(void*)(clash+gaps*gaps);
  static unsigned short copy[1<<18];memcpy(copy,body,places*2);body=copy;
  srand(atoi(v[4])*7919);fill();double best=cost(),start=best;time_t end=time(0)+atoi(v[2]);unsigned char old[999];int tries=0;
  static int uses[999];for(int i=0;i<places;i++)if(!body[i])uses[body[++i]-0xE000]++;
  while(time(0)<end){
    memcpy(old,name,gaps);
    for(int n=1+rand()%2;n--;){
      int k=rand()%gaps,c,x=name[k];
      do c=rand()%4?name[rand()%gaps]:"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"[rand()%53];while(c==x);
      name[k]=c;                                  // whoever clashes with the new name takes the old one, and so on
      for(int i=0;i<gaps;i++)if(clash[k*gaps+i]&&name[i]==c)name[i]=x;}
    int ok=1;for(int i=0;i<gaps&&ok;i++)for(int j=0;j<i;j++)if(clash[i*gaps+j]&&name[i]==name[j]){ok=0;break;}
    double now=1e9;if(ok)fill(),now=cost(),tries++;
    if(now<=best)best=now;else memcpy(name,old,gaps);}
  f=fopen(v[5],"w");for(int i=0;i<gaps;i++)fprintf(f,"%d ",name[i]);fclose(f);
  printf("%.1f -> %.1f in %d tries, %s\n",start,best,tries,v[5]);return 0;}
int main(int n,char**v){
  if(!strcmp(v[1],"names")){load("masks.h");return rename_all(v);}
  int find=!strcmp(v[2],"search"),notes;
  FILE*f=fopen(v[find?4:3],"rb");size=notes=fread(text,1,99999,f);fclose(f);
  f=fopen(v[1],"rb");size+=fread(text+size,1,99999,f);fclose(f);
  static const unsigned first[]={0,1,3,7,15,31,63,2,6,5,14};memcpy(masks_,first,sizeof first);
  load("masks.h");
  if(find){
    srand(n>5?atoi(v[5]):time(0));double best=cost();time_t end=time(0)+atoi(v[3]);fprintf(stderr,"%d -> %.1f\n",size,best);
    while(time(0)<end){
      unsigned m[24],c=count_;float s[5]={START,SURE,LEARN,FIRST,LIMIT};memcpy(m,masks_,sizeof m);
      float*all[5]={&START,&SURE,&LEARN,&FIRST,&LIMIT};int what=rand()%10;
      if(what<3)*all[rand()%5]*=.7f+rand()%600/1000.f;
      else if(what<4&&count_<20)masks_[count_++]=rand()%256;
      else if(what<5&&count_>4)masks_[rand()%count_]=masks_[count_-1],count_--;
      else if(what<8)masks_[rand()%count_]^=1<<rand()%8;
      else masks_[rand()%count_]=rand()%256;
      if(LIMIT>250)LIMIT=250;LIMIT=roundf(LIMIT);if(FIRST<1.05f)FIRST=1.05f;
      double now=cost()+count_*1.;      // each guesser costs a byte itself
      if(now<best+(best==0)||0)best=now;else{memcpy(masks_,m,sizeof m);count_=c;for(int i=0;i<5;i++)*all[i]=s[i];}}
    fprintf(stderr,"best %.1f with %u guessers\n",best,count_);show(stdout);return 0;}
  double b=cost();fprintf(stderr,"%s: %d -> %d bytes (%.1f)\n",v[1],size,used,b);
  FILE*o=fopen(v[2],"w");fprintf(o,"#define TEXT_SIZE %d\n#define SONG_SIZE %d\nstatic const unsigned char packed[]={",size,notes);for(int i=0;i<used+0;i++)fprintf(o,"%d,",packed[i]);fprintf(o,"0};\n");fclose(o);return 0;}
