/**
 * 原信息（以下为未修改信息）
 * 
 * @file HelloWorld.ino
 * @author HalfSweet (Email:HalfSweet@HalfSweet.cn or QQ:2522182733)
 * @brief 该文件为墨水屏驱动显示Hello World的示例程序，此文件仅仅作为最简单的点亮屏幕，具体的函数用法请参阅文档
 * @version 0.1
 * @date 2022-01-30
 *
 * @copyright Copyright (c) 2022
 *
 *
 *
 *扩展信息(以下为修改过信息）
 *原作者项目地址:GitHub - HalfSweetStudio/EPaperDrive
 *
 *
 *各灰度图片取模说明
 *
 *2灰度（单色)/水平扫描/自底部之顶部扫描/反色（阴码）400*300（约14kb）
 *2灰度小图（单色）垂直扫描
 *4灰度/垂直扫描/反色（阴码）（图片高度必须为4得倍数）400*300（约29kb）
 *16灰度/垂直扫描/反色（阴码）400*300（约56kb）
 *
 *声明:
 *
 *基于“HalfSweet”大佬开源项目修改
 *
 *开源协议参考原作者
 *
 *@shilihualang
 *@2022-9-18
 */

#include <Arduino.h>
#include "EPaperDrive.h"//屏幕驱动库
#include "GUI_Paint.h"//GUI绘制库
#include "imagedata.h"//tupian
#include <stdlib.h>

//示例图片

#include "tupian_tubiao.h"//图标

#include "tupian_quan_1.h"//单色图片1/400*300（约14kb）
#include "tupian_quan_2.h"//单色图片2/400*300（约14kb）
#include "tupian_4_quan.h"//4灰度图片1/400*300（约29kb）
#include "tupian_16_quan.h"//16灰度图片2/400*300（约56kb）

#include "tupian_16_quan1.h"//16灰度图片2/400*300（约56kb）

/*
#include "tupian16_1.h"//16灰度小图片1/  100*120分辨率（约4kb）
#include "tupian16_2.h"//16灰度小图片2/  100*120分辨率（约4kb）

#include "tupian4_1.h"//4灰度小图片1/  100*120分辨率（约2kb）
#include "tupian4_2.h"//4灰度小图片2/  100*120分辨率（约2kb）

#include "tupian16ceshi.h"//16灰度图片2/400*300（约56kb）

#include "tupian16ceshi001.h"//16灰度图片2/400*300（约56kb）
*/

//io定义
#define CS 15
#define RST 26
#define DC 27
#define BUSY 25

#define CLK 14
#define DIN 13
EPaperDrive EPD(0, CS, RST, DC, BUSY, CLK, DIN); //io实例化

/* 清屏（1秒）
 * 全刷测试/图1（1秒）********1
 * 
 * 清屏（1秒）
 * 全刷测试/画图（1秒）********2
 * 
 * 清屏（1秒）
 * 局刷测试/图2（1秒）********3
 * 
 * 清屏（1秒）
 * 局刷测试+时钟显示（16秒）********4
 *  
 * 清屏（1秒）
 * 4灰阶测试（1秒）********5
 * 
 * 清屏（1秒）
 * 4灰阶图片测试（1秒）********6
 * 
 * 清屏（1秒）
 * 16灰阶测试（1秒）********7
 * 
 * 清屏（1秒）
 * 16灰阶图片测试（1秒）********8
 * 
 * 扩展操作（划线
 * 
 * 
 *
 */
 
#define EPD_4IN2_WIDTH       400
#define EPD_4IN2_HEIGHT      300

  UBYTE *BlackImage;//新建图片指针

void setup()
{
  delay(1000);
Serial.begin(115200);
delay(1000);
Serial.println("串口初始");

 Serial.println("");
 delay(1000);
for(int i=0;i<10;i++){
delay(500);
 Serial.print("*");

}

  Serial.println("     ");
  Serial.println("/*刷新开始*/");
//设置图像
    UWORD Imagesize = ((EPD_4IN2_WIDTH % 8 == 0) ? (EPD_4IN2_WIDTH / 8 ) : (EPD_4IN2_WIDTH / 8 + 1)) * EPD_4IN2_HEIGHT;
  if ((BlackImage = (UBYTE *)malloc(Imagesize)) == NULL) {
 
    while (1);
  }

    Serial.println("新建图像缓存");

  Paint_NewImage(BlackImage, EPD_4IN2_WIDTH, EPD_4IN2_HEIGHT, 0, WHITE);//新建图像缓存

///演示开始


  delay(1000);
  Serial.println("全刷清屏");
  Paint_Clear(WHITE); //图片设置全白
  EPD.EPD_init_Full();//全刷初始化        
  EPD.EPD_Dis_Full((uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片全刷屏幕
   Serial.println("清屏完毕");
  //EPD.deepsleep();//让屏幕进入休眠模式
  delay(1000);
  
  Serial.println("开始全刷图片/001");

//全刷测试（刷新图1）
  EPD.EPD_init_Full();//全刷初始化        
  EPD.EPD_Dis_Full((uint8_t *)gImage_1huidu_quan, 1); //将缓存中的图像传给屏幕控制芯片全刷屏幕
  EPD.deepsleep();//让屏幕进入休眠模式
    Serial.println("全刷已完成");
  delay(4000);

    qingping();//清屏（此处简写了程序）

    delay(1000);

  EPD.EPD_init_Full();//全刷初始化
  
//绘制内容

//电子墨水屏
//SSD1619
//4.2英寸墨水屏
//400*300分辨率
//0.3秒局刷
//1.5秒全刷
//0.9秒局刷4灰度图片
//4.5秒局刷16灰度图片
Paint_Clear(WHITE); //图片设置全白

  Serial.println("绘制内容");
  
Paint_DrawString_CN(200, 20, "电子墨水屏", &Font12CN, BLACK, WHITE);
Paint_DrawString_CN(200, 35, "IC-SSD1619", &Font12CN, BLACK, WHITE);
Paint_DrawString_CN(200, 50, "4.2英寸墨水屏", &Font12CN,BLACK, WHITE);
Paint_DrawString_CN(200, 65, "400x300分辨率", &Font12CN,BLACK, WHITE);
Paint_DrawString_CN(200, 80, "0.3秒局刷", &Font12CN,BLACK, WHITE);
Paint_DrawString_CN(200, 95, "1.5秒全刷", &Font12CN, BLACK, WHITE);
Paint_DrawString_CN(200, 110, "0.9秒局刷4灰度图片", &Font12CN, BLACK, WHITE);
Paint_DrawString_CN(200, 125, "4.5秒局刷16灰度图片", &Font12CN, BLACK, WHITE);

Paint_DrawCircle(192, 26, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 41, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 56, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 71, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 86, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 101, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 116, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
Paint_DrawCircle(192, 131, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);

  Paint_DrawPoint(10, 80, BLACK, DOT_PIXEL_1X1, DOT_STYLE_DFT);
  Paint_DrawPoint(10, 90, BLACK, DOT_PIXEL_2X2, DOT_STYLE_DFT);
  Paint_DrawPoint(10, 100, BLACK, DOT_PIXEL_3X3, DOT_STYLE_DFT);
  Paint_DrawLine(20, 70, 70, 120, BLACK, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
  Paint_DrawLine(70, 70, 20, 120, BLACK, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
  Paint_DrawRectangle(20, 70, 70, 120, BLACK, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
  Paint_DrawRectangle(80, 70, 130, 120, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
  Paint_DrawCircle(45, 95, 20, BLACK, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
  Paint_DrawCircle(105, 95, 20, WHITE, DOT_PIXEL_1X1, DRAW_FILL_FULL);
  Paint_DrawLine(85, 95, 125, 95, BLACK, DOT_PIXEL_1X1, LINE_STYLE_DOTTED);
  Paint_DrawLine(105, 75, 105, 115, BLACK, DOT_PIXEL_1X1, LINE_STYLE_DOTTED);

  Paint_DrawNum(10, 35, 123456789, &Font12, BLACK, WHITE);
  Paint_DrawNum(10, 50, 987654321, &Font16, WHITE, BLACK);
  Paint_DrawString_CN(10, 20, "你好 世界", &Font12CN, BLACK, WHITE);
  
EPD_Show_Picture(0,150,400,144,gImage_gImage_chengshi400x144,0);

//Paint_DrawString_CN(130, 20, "项目地址", &Font12CN,BLACK, WHITE);//地址

  Serial.println("绘制完成，上传图片数据开始刷图/002");

  EPD.EPD_Dis_Full((uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片全刷屏幕

  EPD.deepsleep();//让屏幕进入休眠模式
  
Serial.println("全刷完成");

//局刷模式  

  delay(4000);
   qingping();
   delay(1000);
   
   Serial.println("开始局刷图片/003");
  EPD.EPD_init_Part(); //局刷的初始化
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)gImage_2huidu_quan, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  EPD.deepsleep();//让屏幕进入休眠模式
Serial.println("局刷完成");

     delay(4000);
   qingping();
    delay(1000);

    

  EPD.EPD_init_Part(); //局刷的初始化
//绘制初始图片
Serial.println("绘制内容");
  Paint_DrawPoint(10, 80, BLACK, DOT_PIXEL_1X1, DOT_STYLE_DFT);
  Paint_DrawPoint(10, 90, BLACK, DOT_PIXEL_2X2, DOT_STYLE_DFT);
  Paint_DrawPoint(10, 100, BLACK, DOT_PIXEL_3X3, DOT_STYLE_DFT);
  Paint_DrawLine(20, 70, 70, 120, BLACK, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
  Paint_DrawLine(70, 70, 20, 120, BLACK, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
  Paint_DrawRectangle(20, 70, 70, 120, BLACK, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
  Paint_DrawRectangle(80, 70, 130, 120, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
  Paint_DrawCircle(45, 95, 20, BLACK, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
  Paint_DrawCircle(105, 95, 20, WHITE, DOT_PIXEL_1X1, DRAW_FILL_FULL);
  Paint_DrawLine(85, 95, 125, 95, BLACK, DOT_PIXEL_1X1, LINE_STYLE_DOTTED);
  Paint_DrawLine(105, 75, 105, 115, BLACK, DOT_PIXEL_1X1, LINE_STYLE_DOTTED);
  
  Serial.println("绘制完成，开始首次局刷/004");
  
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

    Serial.println("局刷:电子墨水屏/004");
Paint_DrawString_CN(200, 20, "电子墨水屏", &Font12CN, BLACK, WHITE);
Paint_DrawCircle(192, 26, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:IC-SSD1619/004");
Paint_DrawString_CN(200, 35, "IC-SSD1619", &Font12CN, BLACK, WHITE);
Paint_DrawCircle(192, 41, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:4.2英寸墨水屏/004");
Paint_DrawString_CN(200, 50, "4.2英寸墨水屏", &Font12CN,BLACK, WHITE);
Paint_DrawCircle(192, 56, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:400x300分辨率/004");
Paint_DrawString_CN(200, 65, "400x300分辨率", &Font12CN,BLACK, WHITE);
Paint_DrawCircle(192, 71, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:0.3秒局刷/004");
Paint_DrawString_CN(200, 80, "0.3秒局刷", &Font12CN,BLACK, WHITE);
Paint_DrawCircle(192, 86, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:1.5秒全刷/004");
Paint_DrawString_CN(200, 95, "1.5秒全刷", &Font12CN, BLACK, WHITE);
Paint_DrawCircle(192, 101, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:0.9秒局刷4灰度图片/004");
Paint_DrawString_CN(200, 110, "0.9秒局刷4灰度图片", &Font12CN, BLACK, WHITE);
Paint_DrawCircle(192, 116, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷:4.5秒局刷16灰度图片/004");
Paint_DrawString_CN(200, 125, "4.5秒局刷16灰度图片", &Font12CN, BLACK, WHITE);
Paint_DrawCircle(192, 131, 2, BLACK, DOT_PIXEL_1X1, DRAW_FILL_FULL);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);

  Serial.println("局刷图标/004");
 EPD_Show_Picture(0,150,400,144,gImage_gImage_chengshi400x144,0);
EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
  delay(1000);


//模拟时钟显示
int s=19;


 EPD.EPD_init_Part(); //局刷的初始化

    Serial.println("局刷模拟时钟显示/004");
for(int i=0;i<11;i++){
    Paint_Clear(WHITE); //图片设置全白
 Paint_DrawNum(10, 20, 11, &Font16, BLACK, WHITE);
Paint_DrawNum(46, 20, 59, &Font16, BLACK, WHITE);
Paint_DrawString_CN(34, 20, "：", &Font12CN,BLACK, WHITE);
Paint_DrawString_CN(70, 20, "：", &Font12CN,BLACK, WHITE);
 Paint_DrawNum(82, 20, s, &Font16, BLACK, WHITE);//绘制数字
 Serial.print("11:59:");
Serial.println(s);
s=s+1;

  EPD.EPD_Dis_Part(0, 50,0, 150, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
delay(1000);
}
  Serial.println("局刷模拟时钟显示完毕/004");

 EPD.deepsleep();//让屏幕进入休眠模式
//下面是灰度显示

delay(4000);
 Serial.println("    ");
  Serial.println("/*下面进入灰度显示*");

/*简单说明局刷灰度图片原理（具体详见说明）
 * 
 * 以局刷灰阶示例看，单次刷新得灰度比较浅，使用多次叠加，即可叠加不同深度
 * 
 * 灰度图片，是以单张灰度图片，分离每灰度图片，然后合并叠加成灰度图片
 * 
 */



//清屏

     delay(1000);
   qingping();//清屏******5
    delay(1000);

   // 4灰阶测试

  Serial.println("4灰阶刷新/005");
  
int x=100,y=300;

EPD.EPD_init_Part_4gray(); //4灰度初始化（必须
 Paint_Clear(WHITE); //图片设置全白（必须

Serial.println("*");
for(int i=0;i<3;i++){//4灰度图片刷新需要叠加3次（必须
  Serial.print("*");
Paint_DrawRectangle(0,0,x,y,BLACK,DOT_PIXEL_1X1, DRAW_FILL_FULL);//画方形

   EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
   x=x+100;//4灰阶图像，高度不变，总宽400，每次叠加100
}
Serial.println("4灰阶刷新完毕");
 EPD.deepsleep();//让屏幕进入休眠模式
     delay(4000);


     
 // 16灰阶测试

//清屏******3
 delay(1000);
   qingping();
    delay(1000);


Serial.println("16灰阶刷新/006");  
x=25;
y=300;
 Paint_Clear(WHITE); //图片设置全白
EPD.EPD_init_Part_16gray(); //初始化16灰阶图片（必须

Serial.println("*");
for(int i=0;i<15;i++){//16灰阶循环15次
 Serial.print("*");
Paint_DrawRectangle(0,0,x,y,BLACK,DOT_PIXEL_1X1, DRAW_FILL_FULL);//

   EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //将缓存中的图像传给屏幕控制芯片局新屏幕
   x=x+25;
}

 Serial.println("16灰阶刷新完毕");
  EPD.deepsleep();//让屏幕进入休眠模式
 delay(4000); 
 


 // 4灰阶图片测试


 /*完整4/16灰阶图片刷新流程
  * 1：全刷清屏
  * 2：图片设置全白
  * 3：4/16灰度初始化
  * 4：循环3/15次{包含
  * 6：图片灰度图层分割
  * 7：局刷叠加灰度
  * 8：}结束
  * 10;休眠
  */
     delay(1000);
   qingping();//全刷清屏
    delay(1000);


Serial.println("4灰阶图片刷新/007");
int hud=0;//设置灰度图片层数
EPD.EPD_init_Part_4gray(); //4灰度初始化
 Paint_Clear(WHITE); //图片设置全白
  Serial.println("*"); 
for(int i=0;i<3;i++){//循环3次

    Serial.print("*");
EPD.DrawXbm_p_4gray(0,0,400,300,(uint8_t *)gImage_4huiceshi,hud);//提取灰度图片图层
   EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //局刷叠加灰度
hud=hud+1;//灰度图片图层递加
}
Serial.println("4灰阶图片刷新完毕//并休眠");
 EPD.deepsleep();//让屏幕进入休眠模式
 delay(4000);
 

 // 16灰阶图片测试
delay(1000);
qingping();//全刷清屏
delay(1000);
 Paint_Clear(WHITE); //图片设置全白
 
Serial.println("16灰度图片开始刷新008");


hud=0;//新灰度图片，灰度图层设置0
 Paint_Clear(WHITE); //图片设置全白
EPD.EPD_init_Part_16gray(); //16灰度初始化

  Serial.println("*");
for(int i=0;i<15;i++){//循环15次
 Serial.print("*");
EPD.DrawXbm_p_gray(0,0,400,300,(uint8_t *)gImage_ceshi16hui001,hud);//提取灰度图片图层
   EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //局刷叠加灰度
hud=hud+1;//灰度图层递加
}
Serial.println("16灰度图片刷新完毕");
  
 delay(4000);


 ////// 16灰阶图片测试02
delay(1000);
qingping();//全刷清屏
delay(1000);
 Paint_Clear(WHITE); //图片设置全白
 
Serial.println("16灰度图片开始刷新009");


hud=0;//新灰度图片，灰度图层设置0
 Paint_Clear(WHITE); //图片设置全白
EPD.EPD_init_Part_16gray(); //16灰度初始化

  Serial.println("*");
for(int i=0;i<15;i++){//循环15次
 Serial.print("*");
EPD.DrawXbm_p_gray(0,0,400,300,(uint8_t *)gImage_erciyuan,hud);//提取灰度图片图层
   EPD.EPD_Dis_Part(0, 300,0, 400, (uint8_t *)BlackImage, 1); //局刷叠加灰度
hud=hud+1;//灰度图层递加
}
Serial.println("16灰度图片刷新完毕");
  
 delay(100);

bool i=0;//刷新完毕清屏

if(i==0){
delay(4000);
qingping();//全刷清屏
delay(1000);
}


 
 EPD.deepsleep(); //让屏幕进入休眠模式
  Serial.println("/*试刷已完成，屏幕休眠*/");


  delay(1000);
 
 /*下面扩展操作*/
 /*
 delay(1000);
  Serial.println("扩展刷新操作");
 delay(1000);

//现在没时间，只后在更新扩展玩法
  Serial.println("试刷以完成，屏幕休眠");
  EPD.deepsleep(); 
  */
}

void loop()
{
  delay(1); 
}



void qingping(){//清屏，此项目用来简写程序
  
  Serial.println("全刷清屏");
 Paint_Clear(WHITE); //图片设置全白
  EPD.EPD_init_Full();//全刷初始化        
  EPD.EPD_Dis_Full((uint8_t *)BlackImage, 3); 
    Serial.println("清屏完毕");
  EPD.deepsleep();//让屏幕进入休眠模式

  return;
}
