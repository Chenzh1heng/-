#include <Servo.h>

// 定义PPM信号输入的引脚（必须是中断引脚，Nano上D2/D3是中断引脚）
#define PPM_PIN 2

// 定义舵机输出引脚
#define SERVO_PIN 9

// 定义通道数量（航模遥控器有8个通道数）
#define CHANNEL_NUM 8

// 创建舵机对象
Servo myServo;

// 变量用于存储PPM信号解析结果
volatile unsigned long pulseStart = 0;
volatile int ppmValues[CHANNEL_NUM];
volatile int currentChannel = 0;

void setup() {
  // 初始化串口，用于调试输出
  Serial.begin(115200);//8个通道数据量大，怕9600溢出数据丢失，直接用115200baud

  // 设置PPM引脚为输入
  pinMode(PPM_PIN, INPUT);

  // 初始化ppmValues数组
  for (int i = 0; i < CHANNEL_NUM; i++) {
    ppmValues[i] = 0;
  }

  // 附着中断：监听PPM_PIN的上升沿和下降沿
  attachInterrupt(digitalPinToInterrupt(PPM_PIN), ppmInterruptHandler, CHANGE);

  // 将舵机连接到指定引脚
  myServo.attach(SERVO_PIN);
}
//整个代码的主函数
void loop() {
  // 这个示例中，我们假设遥控器的通道1（通常是右手摇杆上下）控制舵机
  int servoValue = map(ppmValues[0], 1000, 2000, 36, 82); // 将1000-2000us映射到36-82°(基于sjtu冷烨的论文设置的角度)
  //Q:提问同学们ppmValues[0]代表什么？  ppmValues[0]就是指的ppmInterruptHandler()中断处理函数中解析出来的1通道的数值吗
  servoValue = constrain(servoValue, 36, 82); // 确保servoValue值在36到82内

  // 将映射后的值写入舵机
  myServo.write(servoValue);

  // 通过串口监视器打印原始PPM值和映射后的舵机值，用于调试
  Serial.print("Ch1 Raw: ");
  Serial.print(ppmValues[0]);
  Serial.print(" us -> Servo Angle: ");
  Serial.println(servoValue);

  // 短暂延迟，避免串口输出过快
  delay(50);
}

// 中断处理函数（其实本质上就是一种特殊的子程序！）：用于解析PPM信号（从连续的PPM信号流中，解析出已经打包好的八个通道的数据）
void ppmInterruptHandler() {
  unsigned long currentTime = micros(); // 获取当前时间(微秒)

  if (digitalRead(PPM_PIN) == HIGH) {
    // 如果是上升沿，记录时间
    pulseStart = currentTime;
  } else {
    // 如果是下降沿，计算脉冲持续时间
    unsigned long pulseWidth = currentTime - pulseStart;

    if (pulseWidth > 3000) {
      // 如果脉冲宽度大于3000us，说明是一个同步帧头，重置通道计数器（同步帧头是告诉接收设备8个数据已经结束，接下来是新的一轮）
      currentChannel = 0;
    } else {
      // 否则，存储脉冲宽度到对应的通道
      if (currentChannel < CHANNEL_NUM) {
        ppmValues[currentChannel] = pulseWidth;
        currentChannel++;
      }
    }
  }
}