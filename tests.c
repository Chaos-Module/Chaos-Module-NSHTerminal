#include <assert.h>
#include <string.h>
#include "src/main.c"
static int start_result,starts,closed=0,closing=0,writes,write_error;
static uint32_t input_state=2;static uint8_t sent_bytes[513];static char input_bytes[513]="echo hello";
static int32_t start(uint32_t o){assert(o==2);starts++;return start_result;}
static int32_t write(uint32_t o,const uint8_t*b,uint32_t n){assert(o==2&&n<=512);if(write_error)return -11;memcpy(sent_bytes,b,n);sent_bytes[n]=0;writes++;return 0;}
static int32_t read(uint32_t o,uint8_t*out,uint32_t n){(void)out;assert(o==2&&n==512);return 0;}
static int32_t close_terminal(uint32_t o){assert(o==2);closed++;return closing?-16:0;}
static int32_t request(uint32_t o,const uint8_t*s,uint32_t n,uint32_t a){assert(o==2&&s&&n<512&&a==11);return 0;}
static int32_t read_input(uint32_t o,uint8_t*out,uint32_t n,uint32_t *s){assert(o==2&&n==513);strcpy((char*)out,input_bytes);*s=input_state;return strlen(input_bytes);}
static void redraw(uint32_t o){assert(o==2);}
static int32_t layout(uint32_t o,int32_t x,uint32_t gap){assert(o==2&&x==2&&gap==0);return 0;}
static int panel_calls,pairs,navigated;
static int32_t panel(uint32_t o,const uint8_t*t,uint32_t n,uint32_t h,int32_t y){assert(o==2&&t&&n<=1024&&h==263&&y==-1);panel_calls++;return 0;}
static int32_t pair(uint32_t o,const char*l,uint32_t a,const char*r,uint32_t b){assert(o==2&&l&&r&&a&&b);pairs++;return 0;}
static int32_t navigate(uint32_t o,uint32_t mode){assert(o==2&&mode==3);navigated++;return 0;}
int main(void){
 cube_terminal_host_v1 h={.settings={.display={.calendar={.host={.size=sizeof(h),.abi=1,.owner=2,.redraw=redraw,.read_input=read_input}}},.request_text=request},.terminal_start=start,.terminal_write=write,.terminal_read=read,.terminal_close=close_terminal};
 assert(cube_plugin.activate(&h.settings.display.calendar.host)==0);
 cube_controls_ui_v1 ui={.input={.chinese={.keyboard={.layout={.file={.file={.directory={.ui={.size=sizeof(ui),.abi=1,.owner=2}}},.navigate=navigate},.configure_page=layout}}}},.text_panel=panel,.action_pair=pair};
 assert(cube_plugin.render(0,&ui.input.chinese.keyboard.layout.file.file.directory.ui)==0&&panel_calls==1&&pairs==5);
 assert(cube_plugin.event(0,7)==0&&starts==1);
 start_result=-5;used=0;assert(cube_plugin.event(0,7)==0);
 assert(used && strstr((char*)history,"终端任务启动失败"));
 start_result=-16;used=0;assert(cube_plugin.event(0,7)==0);
 assert(used && strstr((char*)history,"会话仍在运行"));
 start_result=0;
 assert(cube_plugin.event(0,3)==0);assert(cube_plugin.event(0,11)==0&&writes==1&&strcmp((char*)sent_bytes,"echo hello\n")==0);
 write_error=1;assert(cube_plugin.event(0,3)==0);assert(cube_plugin.event(0,11)==0&&draft_length==10);write_error=0;
 input_state=3;assert(cube_plugin.event(0,3)==0);assert(cube_plugin.event(0,11)==0&&writes==1);
 assert(cube_plugin.event(0,4)==0&&sent_bytes[0]=='\n');assert(cube_plugin.event(0,5)==0&&sent_bytes[0]==3);
 assert(cube_plugin.event(0,6)==0&&strcmp((char*)sent_bytes,"exit\n")==0);
 used=0;sequence_length=0;const uint8_t sample[]={27,'[','3','1','m',0xe4,0xb8,0xad,'\n'};
 for(unsigned i=0;i<sizeof(sample);i++)output(sample[i]);assert(used==4&&!memcmp(history,"中\n",4));
 output(0xff);assert(history[used-1]=='?');
 used=scroll=0;sequence_length=escape=0;
 const char *banner="[NSH started]\nNuttShell (NSH)\nap> ls";
 for(unsigned i=0;banner[i];i++)output((uint8_t)banner[i]);
 uint8_t banner_view[1025];view(banner_view);assert(strcmp((char*)banner_view,banner)==0&&line_count()==3);
 assert(advance('W')>advance('i')&&advance(0xe4)==11);
 for(unsigned i=0;i<10000;i++)output('a');assert(used<=HISTORY);uint8_t text[1025];assert(view(text)<1025);
 assert(cube_plugin.event(0,10)==0);assert(cube_plugin.render(0,&ui.input.chinese.keyboard.layout.file.file.directory.ui)==0&&navigated==1);
 closing=1;assert(cube_plugin.deactivate()==-16&&api);closing=0;assert(cube_plugin.deactivate()==0&&!api&&closed==2);
 return 0;
}
