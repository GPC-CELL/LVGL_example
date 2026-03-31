#include "my_gui.h"
#include "lvgl.h"

/*获取当前活动屏幕的宽高*/
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
//窗帘状态枚举（状态机：管理窗帘的3种核心状态）
typedef enum{
    CURTAIN_CLOSED,//完全收起（隐藏在屏幕顶部外）
    CURTAIN_OPENED,//完全展开
    CURTAIN_DRAGGING//正在拖动中
}curtain_state_t;

static lv_obj_t* g_scr_main;//主屏幕（根容器，底层页面）
static lv_obj_t* g_cont_curtain;// 窗帘容器（要滑动的抽屉/面板）
static curtain_state_t g_curtain_state=CURTAIN_CLOSED;// 初始状态：收起
static lv_coord_t g_drag_start_y=0;// 手指按下时的Y坐标（拖动起点）
static lv_coord_t g_curtain_start_y=0;// 拖动开始时，窗帘的Y坐标

//窗帘动画
static void curtain_anim_to(lv_coord_t target_y,uint32_t duration){
    lv_anim_t a;      // 定义LVGL动画结构体
    lv_anim_init(&a); // 初始化动画
    lv_anim_set_var(&a,g_cont_curtain);// 绑定动画对象：窗帘容器
    // 动画执行函数：每帧修改窗帘的Y坐标（实现上下滑动）
    lv_anim_set_exec_cb(&a,(lv_anim_exec_xcb_t)lv_obj_set_y);
    // 动画起点：当前窗帘Y坐标；动画终点：目标Y坐标
    lv_anim_set_values(&a,lv_obj_get_y(g_cont_curtain),target_y);
    // 动画时长（毫秒）
    lv_anim_set_time(&a,duration);
    // 动画曲线：先快后慢（自然顺滑）
    lv_anim_set_path_cb(&a,lv_anim_path_ease_out);
    lv_anim_start(&a); // 启动动画
    // 根据目标坐标，更新窗帘状态 + 点击穿透标志
    if(target_y==0){
        g_curtain_state=CURTAIN_OPENED;// 目标Y=0 → 完全展开
        // 清除点击拦截
        lv_obj_clear_flag(g_cont_curtain,LV_OBJ_FLAG_CLICKABLE);
    }
    else{
        // 目标Y=-240 → 完全收起
        g_curtain_state=CURTAIN_CLOSED;
        // 开启点击拦截
        lv_obj_add_flag(g_cont_curtain,LV_OBJ_FLAG_CLICKABLE);
    }
}


static void main_screen_drag_event_cb(lv_event_t *e){
    // 获取事件类型（按下/拖动/松手/手势）
    lv_event_code_t code=lv_event_get_code(e);
    // 获取输入设备（触摸屏）
    lv_obj_t* target=lv_event_get_target(e);
    lv_indev_t *indev=lv_indev_get_act();
    if(indev==NULL) return;
    // 事件1：手指按下（记录起始坐标）
    if(code==LV_EVENT_PRESSED){
        lv_point_t press_pos;
        lv_indev_get_point(indev,&press_pos); // 获取手指按下的坐标
        g_drag_start_y=press_pos.y;// 记录手指按下的Y坐标
        g_curtain_start_y=lv_obj_get_y(g_cont_curtain); // 记录窗帘当前Y坐标
        return;
    }
    // 事件2：手指按住拖动（实时跟随滑动）
    if(code==LV_EVENT_PRESSING){
        lv_point_t current_pos;
        lv_indev_get_point(indev,&current_pos);// 获取手指当前坐标
        lv_coord_t delta_y=current_pos.y-g_drag_start_y;// 计算拖动偏移量
        lv_coord_t target_y=g_curtain_start_y+delta_y; // 窗帘目标Y坐标
        // 限制滑动范围：只能在 -240 ~ 0 之间移动（不超出屏幕）
        if(target_y<-SCREEN_HEIGHT)
            target_y=-SCREEN_HEIGHT;
        if(target_y>0)
            target_y=0;
        lv_obj_set_y(g_cont_curtain,target_y);// 实时设置窗帘位置
        g_curtain_state=CURTAIN_DRAGGING;
        return;
    }
    // 事件3：手指松开（自动吸附动画）
    if(code==LV_EVENT_RELEASED){
        lv_coord_t current_y=lv_obj_get_y(g_cont_curtain);
        // 松手判断：滑过屏幕一半 → 自动展开；否则自动收起
        if(current_y>-SCREEN_HEIGHT/2){
            curtain_anim_to(0,300);
        }
        else{
            curtain_anim_to(-SCREEN_HEIGHT,300);
        }
        return;
    }
    //事件4：手势滑动（展开状态下，向上滑 → 收起）
    if(code==LV_EVENT_GESTURE&&g_curtain_state==CURTAIN_OPENED){
        lv_dir_t dir=lv_indev_get_gesture_dir(indev);
        if(dir==LV_DIR_TOP){ // 判断手势方向：向上
            curtain_anim_to(-SCREEN_HEIGHT,300);
        }
    }
}

void my_gui(void)
{
   g_scr_main=lv_obj_create(NULL);
   lv_obj_set_size(g_scr_main,SCREEN_WIDTH,SCREEN_HEIGHT);

   lv_obj_set_style_pad_all(g_scr_main,0,0);
   lv_obj_set_style_border_width(g_scr_main,0,0);

   lv_obj_add_event_cb(g_scr_main,main_screen_drag_event_cb,LV_EVENT_ALL,NULL);

   lv_obj_t* label1=lv_label_create(g_scr_main);
   lv_label_set_text(label1,"main");

   g_cont_curtain=lv_obj_create(g_scr_main);
   lv_obj_set_size(g_cont_curtain,SCREEN_WIDTH,SCREEN_HEIGHT);
   lv_obj_set_pos(g_cont_curtain,0,-SCREEN_HEIGHT);
   lv_obj_set_style_pad_all(g_cont_curtain,0,0);

   lv_obj_t* label2=lv_label_create(g_cont_curtain);
   lv_label_set_text(label2,"cont_curtain");

   lv_scr_load(g_scr_main);
}
