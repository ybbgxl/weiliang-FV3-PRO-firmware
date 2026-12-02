#include "stc8g.h"

// --- 引脚定义 ---
sbit IR_PIN = P3^2;
sbit MOTOR_PIN1 = P5^4;
sbit MOTOR_PIN2 = P5^5;
sbit MOTOR_PIN3 = P3^3;
sbit MOTOR_PIN4 = P3^1; // TXD，烧录完千万记得拔线
sbit LED_PIN    = P3^0; // RXD，指示灯控制引脚

// 10微秒延时
void Delay10us() {
    unsigned char i = 78; while (--i);
}

// 毫秒级延时，控制马达转动时长
void Delay_ms(unsigned int ms) {
    unsigned int i;
    while(ms--) {
        for(i=0; i<2400; i++); 
    }
}

unsigned int Measure_Low_Pulse() {
    unsigned int count = 0;
    while (IR_PIN == 0) {
        Delay10us();
        count++;
        if (count > 500) return 0; 
    }
    return count;
}

// ==========================================
// --- 指示灯状态控制 ---
// ==========================================

void LED_Standby() {
    // 设为高阻态（悬空）：利用硬件漏电，让双灯同时微亮，混合出待机色
    P3M0 &= ~0x01; 
    P3M1 |= 0x01; 
}

void LED_Red() {
    // 推挽输出。假设 0 是红灯 (如果测出来是蓝灯，就把这里的 0 改成 1)
    P3M0 |= 0x01; 
    P3M1 &= ~0x01;
    LED_PIN = 0; 
}

void LED_Blue() {
    // 推挽输出。假设 1 是蓝/绿灯 (如果测出来是红灯，就把这里的 1 改成 0)
    P3M0 |= 0x01; 
    P3M1 &= ~0x01;
    LED_PIN = 1; 
}

// ==========================================
// --- 马达逻辑 ---
// ==========================================

void Motor_Init() {
    P5M0 |= 0x30; P5M1 &= ~0x30; 
    P3M0 |= 0x0A; P3M1 &= ~0x0A; 
    MOTOR_PIN1 = 0; MOTOR_PIN2 = 0; MOTOR_PIN3 = 0; MOTOR_PIN4 = 0;
    
    // 初始化为双色待机模式
    LED_Standby();
}

void Motor_Stop() {
    // 注意：这里只停马达，不切灯光，防止闪烁！
    MOTOR_PIN1 = 0; MOTOR_PIN2 = 0; MOTOR_PIN3 = 0; MOTOR_PIN4 = 0;
}

void Motor_Vol_Up() {
    LED_Red(); // 动作前先切红灯
    MOTOR_PIN1 = 1; MOTOR_PIN2 = 0; MOTOR_PIN3 = 1; MOTOR_PIN4 = 0;
}

void Motor_Vol_Down() {
    LED_Blue(); // 动作前先切蓝灯
    MOTOR_PIN1 = 0; MOTOR_PIN2 = 1; MOTOR_PIN3 = 0; MOTOR_PIN4 = 1;
}

// ==========================================
// --- 核心防闪烁连发检测 (等待松手) ---
// ==========================================
void Wait_Or_Standby() {
    unsigned int wait_count = 0;
    // 等待 100 毫秒。如果 100ms 内没有新的红外信号来，就认为是“松手了”
    while (IR_PIN == 1) {
        Delay10us();
        wait_count++;
        // 10000 次 * 10us = 100ms
        if (wait_count > 10000) { 
            LED_Standby(); // 确认为松手，恢复待机双色
            break;
        }
    }
    // 如果 100ms 内 IR_PIN 变 0 了，说明在长按，函数直接退出，保持当前纯净颜色！
}

void main() {
    unsigned int pulse_width;
    unsigned int i, timeout;
    unsigned int ir_data;

    Motor_Init();

    while (1) {
        if (IR_PIN == 0) {
            pulse_width = Measure_Low_Pulse();
            
            // 索尼 2.4ms 引导码
            if (pulse_width > 200 && pulse_width < 280) {
                ir_data = 0;
                for (i = 0; i < 15; i++) { 
                    timeout = 0;
                    while (IR_PIN == 1) { 
                        Delay10us();
                        if (timeout++ > 300) break;
                    }
                    if (timeout > 300) break;
                    
                    pulse_width = Measure_Low_Pulse(); 
                    
                    if (pulse_width > 80 && pulse_width < 160) {
                        ir_data |= (1 << i); 
                    }
                }
                
                // 成功解析按键
                if (i > 5) {
                    if (ir_data == 0x0092) {        // 音量 +
                        Motor_Vol_Up();
                        Delay_ms(150);
                        Motor_Stop();
                        Wait_Or_Standby();          // 检测是否松手
                    } else if (ir_data == 0x0093) { // 音量 -
                        Motor_Vol_Down();
                        Delay_ms(150);
                        Motor_Stop();
                        Wait_Or_Standby();          // 检测是否松手
                    }
                }
            }
        }
    }
}