#include "dsp.h"
#include "led.h"
#include "midi.h"
#include "midiXparser.h"
#include "midi_config.h"
#include "preset_store.h"
#include "mono_mode.h"
#include "audio.h"
#include "masterFX.h"
#include <emscripten/emscripten.h>

extern u8 button_state[NUM_BUTTONS],button_pushes[NUM_BUTTONS];
extern unsigned button_time[NUM_BUTTONS];
extern float **buffers_1, **buffers_2, **buffers_3;
static MasterFX *effects;
static FATFS disk;
static float input[2][256], output[2][256], result[256];
static float *effect_in[]={input[0],input[1]}, *effect_out[]={output[0],output[1]};
static unsigned half=0;
static int focused=-1;
static int latchedGlobal=-1;

static int globalControl(int button){
    switch(button){
        case BUTTON_NUM_MIDI_CHANNEL:return 100;
        case BUTTON_NUM_MATRIX_COLUMN_3:return CC_NUM_PB_UP;
        case BUTTON_NUM_MATRIX_COLUMN_4:return CC_NUM_PB_DOWN;
        default:return -1;
    }
}
static int globalButton(){
    switch(latchedGlobal){
        case 100:return BUTTON_NUM_MIDI_CHANNEL;
        case CC_NUM_PB_UP:return BUTTON_NUM_MATRIX_COLUMN_3;
        case CC_NUM_PB_DOWN:return BUTTON_NUM_MATRIX_COLUMN_4;
        default:return -1;
    }
}
static void applySelectedGlobal(bool turn,bool up){
    int button=ui_mode==UI_MODE_PLAY?globalButton():-1;
    if(button<0){
        if(turn)handle_encoder(up,web_clock);
        else render_leds();
        return;
    }
    // The hardware expects these three controls to stay physically held.
    // Restore the original GPIO state after the web's one-shot selection.
    u8 modifier=button_state[BUTTON_NUM_ALT],pressed=button_pushes[button];
    button_state[BUTTON_NUM_ALT]=0;
    button_pushes[button]=1;
    if(turn)handle_encoder(up,web_clock);
    else render_leds();
    button_state[BUTTON_NUM_ALT]=modifier;
    button_pushes[button]=pressed;
}

static float soft_clip(float x){
    if(x < -3.0f)return -1.0f;
    if(x > 3.0f)return 1.0f;
    return x*(27.0f+x*x)/(27.0f+9.0f*x*x);
}
static float pcm24(float value){
    return std::clamp(int(value*8388608.0f),-8388608,8388607)/8388608.0f;
}
static int cc_for(float *p){
    if(p)for(int i=1;i<NUM_CC;i++)if(CCs[i].p[0]==p)return i;
    return -1;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int web_rate(){return SAMPLE_RATE;}
EMSCRIPTEN_KEEPALIVE void web_init(){
    memset(button_state,1,NUM_BUTTONS);
    mkdir("/sd",0777);
    dsp_init(CTimer::Get());
    effects=newMasterFX();
    initMasterFX(effects,SAMPLE_RATE);
    buildUserInterfaceMasterFX(effects,&ui_glue);
    midi_config_init(&disk);
    init_midi_parser();
    midi_apply_global_config();
    for(unsigned d=0;d<NUM_DSP;d++)for(unsigned v=0;v<NUM_VOICES;v++)*Signals[d].pitch[v]=48;
    preset_store_init(&disk);
    preset_store_finalize_boot_defaults();
    led_init();
    stopSplash();
}
EMSCRIPTEN_KEEPALIVE float *web_audio(){
    if(!half){
        midi_service_steals();
        compute_dsp_1();
        compute_dsp_2();
        compute_dsp_3();
        for(int ch=0;ch<2;ch++)for(int frame=0;frame<256;frame++){
            input[ch][frame]=soft_clip(buffers_1[ch][frame]+buffers_2[ch][frame]+buffers_3[ch][frame]);
        }
        computeMasterFX(effects,256,effect_in,effect_out);
    }
    for(int i=0;i<128;i++)for(int ch=0;ch<2;ch++)result[2*i+ch]=pcm24(output[ch][half*128+i]);
    half^=1;
    web_clock+=2902;
    midi_config_service(web_clock);
    return result;
}
EMSCRIPTEN_KEEPALIVE void web_button(int n,int down){
    if(n<0||n>=NUM_BUTTONS)return;
    button_time[n]=CTimer::Get()->GetTicks()-DEBOUNCE_TIME-1;
    button_state[n]=!down;
    if(down&&n!=BUTTON_NUM_ALT&&n!=BUTTON_NUM_ENCODER){
        latchedGlobal=alt_held()&&ui_mode==UI_MODE_PLAY?globalControl(n):-1;
        focused=cc_for(alt_held()?AltSels[n].p[0]:Sels[n].p[0]);
    }
    process_buttons(CTimer::Get());
}
EMSCRIPTEN_KEEPALIVE void web_turn(int up){
    focused=-1;
    applySelectedGlobal(true,up!=0);
}
EMSCRIPTEN_KEEPALIVE void web_midi(int a,int b,int c){
    int op=a>>4;
    if(op<8||op>14)return;
    if(op==11&&(b==120||b==123)){
        for(unsigned d=0;d<NUM_DSP;d++)for(unsigned v=0;v<NUM_VOICES;v++)*Signals[d].gate[v]=0;
        return;
    }
    handle_midi_byte(a);handle_midi_byte(b);
    if(op!=12&&op!=13)handle_midi_byte(c);
}
EMSCRIPTEN_KEEPALIVE void web_play(int down,int pitch,int velocity){
    int ch=midi_channel>=1&&midi_channel<=16?midi_channel-1:0;
    web_midi((down?0x90:0x80)|ch,pitch,velocity);
}
EMSCRIPTEN_KEEPALIVE void web_panic(){
    for(int i=0;i<128;i++)handle_note_off(i);
    for(unsigned d=0;d<NUM_DSP;d++)for(unsigned v=0;v<NUM_VOICES;v++)*Signals[d].gate[v]=0;
}
EMSCRIPTEN_KEEPALIVE void web_refresh_leds(){applySelectedGlobal(false,false);}
EMSCRIPTEN_KEEPALIVE int web_selected(){
    if(latchedGlobal>=0&&ui_mode==UI_MODE_PLAY)return latchedGlobal;
    if(focused>=0)return focused;
    Param p=param_selected;
    if(p.button<0)return -100;
    if(p.cc)return p.button;
    return cc_for(p.alt?Alts[p.button].p[0]:Mods[p.button].p[0]);
}
EMSCRIPTEN_KEEPALIVE float web_value(int n){return n==100?midi_channel:n>0&&n<NUM_CC&&CCs[n].p[0]?*CCs[n].p[0]:0;}
EMSCRIPTEN_KEEPALIVE float web_min(int n){return n>0&&n<NUM_CC?CCs[n].min:0;}
EMSCRIPTEN_KEEPALIVE float web_max(int n){return n==100?16:n>0&&n<NUM_CC?CCs[n].max:1;}
EMSCRIPTEN_KEEPALIVE int web_mode(){return ui_mode==UI_MODE_SAVE?2:ui_mode==UI_MODE_LOAD?1:ui_mode==UI_MODE_LEARN?3:0;}
EMSCRIPTEN_KEEPALIVE int web_operator(){return -1;}
EMSCRIPTEN_KEEPALIVE int web_slot(){return current_preset_bank<0?-1:current_preset_bank*PRESET_SLOTS+current_preset_slot;}
EMSCRIPTEN_KEEPALIVE int web_channel(){return midi_channel;}
EMSCRIPTEN_KEEPALIVE int web_load(int n){
    if(n<0||n>=PRESET_BANKS*PRESET_SLOTS)return 0;
    preset_mode_bank=n/PRESET_SLOTS;preset_mode_slot_cursor=n%PRESET_SLOTS;
    return preset_load_current_cursor();
}
EMSCRIPTEN_KEEPALIVE int web_save(int n){
    if(n<0||n>=PRESET_BANKS*PRESET_SLOTS)return 0;
    preset_mode_bank=n/PRESET_SLOTS;preset_mode_slot_cursor=n%PRESET_SLOTS;
    return preset_save_current_cursor();
}
EMSCRIPTEN_KEEPALIVE const char *web_patch_name(){return "";}
EMSCRIPTEN_KEEPALIVE int web_builtin(int){return 0;}
EMSCRIPTEN_KEEPALIVE int web_builtin_index(){return -1;}
}
