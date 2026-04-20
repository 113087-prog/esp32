/*=====================================================================================
yesio.net / 2026.03.01 / by nick (Modified for R1/L1/RY control)
# Filename：GoSUMO_PS3_Custom.ino
# Function：GoSUMO 抓地胎模式 - 鍵位自訂版
- 前進後退：右搖桿 (RY)
- 左右轉向：L1鍵 (左轉) / R1鍵 (右轉)
- 低電壓警示：鋰電池電壓低於 5.5V 時，黃光閃爍。
- 降速微動：常按 L2 鍵進入半速模式。
# Toolchain & Libs：ESP32 Arduino Core v3.3.5, dual2s
======================================================================================*/
#include <dual2s.h>

// 宣告硬體物件
Motor m1(DUAL2S_HW::M1A, DUAL2S_HW::M1B);
Motor m2(DUAL2S_HW::M2A, DUAL2S_HW::M2B);
Motor m3(DUAL2S_HW::M3A, DUAL2S_HW::M3B);
Motor m4(DUAL2S_HW::M4A, DUAL2S_HW::M4B);
GoSUMO gs(&m1, &m2, &m3, &m4);
Buzzer bz(DUAL2S_HW::BUZZER); 
stateLED led(DUAL2S_HW::WSLED, 2); 
Power pwr(DUAL2S_HW::BATTERY); 
IR3CH ir(DUAL2S_HW::IR_L, DUAL2S_HW::IR_M, DUAL2S_HW::IR_R); 

// 變數設定
unsigned long lastTime_Battery = 0; 
unsigned long lastTime_PS3 = 0; 
bool PS3isConnectedSafe = false; 
bool LOWPWR_Blink = false;
int SpeedMAX = 1023;
int SpeedSLOW = 500;

// 回呼函式：當搖桿資料更新時執行
void notify() {
  lastTime_PS3 = millis(); 
  PS3isConnectedSafe = true; 

  // 判斷是否按下 L2 進入降速模式
  int topSpeed = Ps3.data.button.l2 ? SpeedSLOW : SpeedMAX;
  
  // 讀取右搖桿 Y 軸 (前後)
  int stick_y = Ps3.data.analog.stick.ry;

  // --- 運動控制邏輯 ---
  if (Ps3.data.button.l1) {
    // 按下 L1：左自旋
    gs.act(GoSUMO::TURN_LEFT, topSpeed);
  } 
  else if (Ps3.data.button.r1) {
    // 按下 R1：右自旋
    gs.act(GoSUMO::TURN_RIGHT, topSpeed);
  } 
  else if (stick_y <= -10) {
    // 右搖桿向上：前進 (並根據推動幅度 map 速度)
    gs.act(GoSUMO::FORWARD, map(stick_y, -10, -128, 150, topSpeed));
  } 
  else if (stick_y >= 10) {
    // 右搖桿向下：後退
    gs.act(GoSUMO::BACKWARD, map(stick_y, 10, 127, 150, topSpeed));
  } 
  else {
    // 以上條件皆不成立：停止
    gs.stop();
  }
}

// 回呼函式：連線成功時執行
void onConnect() {
  bz.alarm(800);
  led.fillColor(stateLED::BLUE);
  Serial.println("PS3 控制器已連接！鍵位：R1右轉/L1左轉/右搖桿前後");
}

// 重啟函式
void reconnectPS3() {
  gs.stop(); 
  delay(100);
  ESP.restart(); 
}

void setup() {
  Serial.begin(115200);
  led.begin();
  bz.alarm(600);

  Ps3.attach(notify); 
  Ps3.attachOnConnect(onConnect); 
  // 請確保此處 MAC Address 與你的搖桿配對資訊一致
  Ps3.begin("20:00:00:00:89:68"); 
}

void loop() {
  // 檢查連線安全：超過 2 秒沒訊號則重啟
  if (Ps3.isConnected() && PS3isConnectedSafe && (millis() - lastTime_PS3 > 2000)) { 
    reconnectPS3(); 
  }

  // 電池電壓檢查 (每 5 秒一次)
  if (millis() - lastTime_Battery > 5000) {
    lastTime_Battery = millis();
    float currentVolt = pwr.read();
    Serial.print("Current Voltage: ");
    Serial.println(currentVolt);

    if (currentVolt < 5.5) { // 低於 5.5V 警示
      if(!LOWPWR_Blink) { 
        led.fillColor(stateLED::YELLOW); 
        LOWPWR_Blink = true; 
      } else { 
        led.clear(); 
        LOWPWR_Blink = false;
      }
    }
  }
}
