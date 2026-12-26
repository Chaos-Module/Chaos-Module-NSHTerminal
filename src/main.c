/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
#define HISTORY 8192u
/* 20px MiSans, 284px viewport. Conservative tenths-of-em advances match
 * the shared component wrapping policy; eight rows fit with line padding. */
#define LINE_UNITS 142u
#define VIEW_LINES 8u
static unsigned advance(uint8_t c) {
 switch(c){
 case 'i':case 'j':case 'l':case 'I':case '.':case ',':case ':':case ';':case '!':case '|':case '\'':return 4;
 case ' ':case '-':case '_':case '/':case '\\':case '(':case ')':case 'f':case 'r':case 't':return 5;
 case 'm':case 'w':case 'M':case 'W':case '@':case '%':return 11;
 default:return c>=128?11:c>='A'&&c<='Z'?9:7;
 }
}
static const cube_terminal_host_v1 *api;
static uint8_t history[HISTORY+1],draft[512];
static uint32_t used,scroll,draft_length;
static int pending,leaving;
static const cube_host_v1 *host(void){return &api->settings.display.calendar.host;}
static unsigned utf8_length(uint8_t c){return c<0x80?1:c>=0xc2&&c<0xe0?2:c<0xf0?3:4;}
static void append(const uint8_t *bytes,uint32_t n) {
 while(used+n>HISTORY){uint32_t drop=0;do {drop++;}while(drop<used && history[drop-1]!='\n');
  for(uint32_t i=drop;i<used;i++)history[i-drop]=history[i];used-=drop;
 }
 for(uint32_t i=0;i<n;i++)history[used++]=bytes[i];history[used]=0;
}
static void note(const char *s){uint32_t n=0;while(s[n])n++;append((const uint8_t*)s,n);}
static uint8_t sequence[4];static unsigned sequence_length,sequence_need,escape;
static void output(uint8_t c){
 if(escape){if(escape==1){escape=c=='['?2:0;return;}if(c>=0x40 && c<=0x7e)escape=0;return;}
 if(c==27){escape=1;return;}
 if(c=='\r')return;
 if(c==8||c==127){if(used){used--;while(used && (history[used]&0xc0)==0x80)used--;history[used]=0;}return;}
 if(!sequence_length){
  if(c=='\n'||c=='\t'||(c>=32&&c<127)){if(c=='\t')c=' ';append(&c,1);return;}
  if(c<0xc2||c>0xf4){if(c>=128)note("?");return;}
  sequence[0]=c;sequence_length=1;sequence_need=utf8_length(c);return;
 }
 if((c&0xc0)!=0x80){sequence_length=0;note("?");output(c);return;}
 sequence[sequence_length++]=c;
 if(sequence_length==sequence_need){
  int valid=!(sequence[0]==0xe0&&sequence[1]<0xa0)&&!(sequence[0]==0xed&&sequence[1]>=0xa0)
    &&!(sequence[0]==0xf0&&sequence[1]<0x90)&&!(sequence[0]==0xf4&&sequence[1]>=0x90);
  if(valid)append(sequence,sequence_need);else note("?");sequence_length=0;
 }
}
/* Row starts are computed, not retained pointers into a moving history buffer. */
static uint32_t line_count(void){
 uint32_t lines=1,width=0;
 for(uint32_t i=0;i<used;){uint8_t c=history[i];unsigned n=utf8_length(c),w=advance(c);
  if(c=='\n'){lines++;width=0;i++;continue;}if(width+w>LINE_UNITS){lines++;width=0;}width+=w;i+=n;
 }return lines;
}
static void receive(void){
 uint32_t before=line_count();uint8_t bytes[512];
 for(unsigned round=0;round<16;round++){int n=api->terminal_read(host()->owner,bytes,sizeof(bytes));if(n<=0)break;
  if(n>(int)sizeof(bytes))break;for(int i=0;i<n;i++)output(bytes[i]);}
 uint32_t after=line_count();if(scroll&&after>before)scroll+=after-before;
}
static uint32_t view(uint8_t out[1025]){
 uint32_t total=line_count();if(scroll>=total)scroll=total-1;
 uint32_t end=total-scroll,start=end>VIEW_LINES?end-VIEW_LINES:0,line=0,width=0,written=0;
 for(uint32_t i=0;i<used && line<end;){
  uint8_t c=history[i];unsigned n=utf8_length(c),w=advance(c);
  if(c!='\n' && width+w>LINE_UNITS){if(line>=start && line+1<end)out[written++]='\n';line++;width=0;}
  if(line>=end)break;
  if(line>=start && written+n<1024)for(unsigned j=0;j<n;j++)out[written++]=history[i+j];
  i+=n;if(c=='\n'){line++;width=0;}else width+=w;
 }
 out[written]=0;return written;
}
static int32_t activate(const cube_host_v1 *h){
 if(!h||h->abi!=1||h->size<sizeof(cube_terminal_host_v1))return -71;
 api=(const cube_terminal_host_v1*)h;used=scroll=draft_length=0;pending=leaving=0;sequence_length=escape=0;
 note("点击开始/重开以启动NSH\n");return 0;
}
static int32_t deactivate(void){
 if(api){int rc=api->terminal_close(host()->owner);if(rc<0)return rc;}
 api=NULL;used=scroll=0;return 0;
}
static const char *title(uint32_t page){(void)page;return "NSH终端";}
static int32_t render(uint32_t page,const cube_ui_v1 *ui){
 if(!api||page||!ui||ui->abi!=1||ui->size<sizeof(cube_controls_ui_v1))return -22;
 const cube_controls_ui_v1 *controls=(const cube_controls_ui_v1*)ui;
 if(leaving){leaving=0;return controls->input.chinese.keyboard.layout.file.navigate(ui->owner,3);}
 controls->input.chinese.keyboard.layout.configure_page(ui->owner,2,0);
 receive();uint8_t text[1025];uint32_t n=view(text);
 if(controls->text_panel(ui->owner,text,n,263,-1)<0)return -22;
 controls->action_pair(ui->owner,"更早输出",1,"更新输出",2);
 controls->action_pair(ui->owner,"输入命令",3,"发送回车",4);
 controls->action_pair(ui->owner,"ctrl-c",5,"发送exit",6);
 controls->action_pair(ui->owner,"开始/重开",7,"清空显示",8);
 controls->action_pair(ui->owner,"最新输出",9,"返回",10);return 0;
}
static void sent(int rc){if(rc==-95)note("\n[当前固件PTY不支持Ctrl-C信号]\n");else if(rc<0)note("\n[发送失败：请检查会话或稍后重试]\n");}
static int32_t event(uint32_t page,uint32_t action){
 if(!api||page)return -22;
 switch(action){
 case 1:scroll+=VIEW_LINES;break;
 case 2:scroll=scroll>VIEW_LINES?scroll-VIEW_LINES:0;break;
 case 3:{int rc=api->settings.request_text(host()->owner,draft,draft_length,11);pending=rc==0;if(rc<0)note("\n[请启用键盘模块]\n");break;}
 case 4:sent(api->terminal_write(host()->owner,(const uint8_t*)"\n",1));break;
 case 5:sent(api->terminal_write(host()->owner,(const uint8_t*)"\3",1));break;
 case 6:sent(api->terminal_write(host()->owner,(const uint8_t*)"exit\n",5));break;
 case 7:{
  int rc=api->terminal_start(host()->owner);
  if(rc==-16)note("\n[会话仍在运行，退出后可重开]\n");
  else if(rc<0)note("\n[终端任务启动失败，请稍后重试]\n");
  break;
 }
 case 8:used=scroll=0;sequence_length=escape=0;break;
 case 9:scroll=0;break;
 case 10:leaving=1;break;
 case 11:{
  if(!pending)return -22;pending=0;uint8_t input[513];uint32_t state=0;int n=host()->read_input(host()->owner,input,sizeof(input),&state);
  if(state==CUBE_INPUT_CANCELLED)break;
  if(state!=CUBE_INPUT_ACCEPTED||n<0||n>511){note("\n[命令最多511字节]\n");break;}
  draft_length=n;for(int i=0;i<n;i++)draft[i]=input[i];draft[n]=0;
  input[n]='\n';int rc=api->terminal_write(host()->owner,input,n+1);sent(rc);
  if(rc==0){draft_length=0;draft[0]=0;}break;
 }
 default:return -22;
 }
 host()->redraw(host()->owner);return 0;
}
const cube_plugin_v1 cube_plugin={.size=sizeof(cube_plugin_v1),.magic=CUBE_DESCRIPTOR_MAGIC,.abi=1,.id="nsh_terminal",.page_count=1,
 .activate=activate,.deactivate=deactivate,.title=title,.render=render,.event=event};
