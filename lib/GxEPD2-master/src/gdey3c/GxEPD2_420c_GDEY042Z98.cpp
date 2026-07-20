// Display Library for SPI e-paper panels from Dalian Good Display and boards from Waveshare.
// Requires HW SPI and Adafruit_GFX. Caution: the e-paper panels require 3.3V supply AND data lines!
//
// based on Demo Example from Good Display: https://www.good-display.com/comp/xcompanyFile/downloadNew.do?appId=24&fid=1369&id=604
// Panel: GDEY042Z98 : https://www.good-display.com/product/387.html
// Controller: SSD1683 : https://v4.cecdn.yun300.cn/100001_1909185148/SSD1683.PDF
//
// Author: Jean-Marc Zingg
//
// Version: see library.properties
//
// Library: https://github.com/ZinggJM/GxEPD2

#include "GxEPD2_420c_GDEY042Z98.h"

GxEPD2_420c_GDEY042Z98::GxEPD2_420c_GDEY042Z98(int16_t cs, int16_t dc, int16_t rst, int16_t busy) :
  GxEPD2_EPD(cs, dc, rst, busy, HIGH, 25000000, WIDTH, HEIGHT, panel, hasColor, hasPartialUpdate, hasFastPartialUpdate)
{
  _use_fast_update = useFastFullUpdate;
}

void GxEPD2_420c_GDEY042Z98::selectFastFullUpdate(bool ff)
{
  _use_fast_update = ff;
}

void GxEPD2_420c_GDEY042Z98::clearScreen(uint8_t value)
{
  clearScreen(value, 0x00);
}

void GxEPD2_420c_GDEY042Z98::clearScreen(uint8_t black_value, uint8_t color_value)
{
  writeScreenBuffer(black_value, color_value);
  refresh(false);
}

void GxEPD2_420c_GDEY042Z98::writeScreenBuffer(uint8_t value)
{
  writeScreenBuffer(value, 0x00);
}

void GxEPD2_420c_GDEY042Z98::writeScreenBuffer(uint8_t black_value, uint8_t color_value)
{
  if (!_init_display_done) _InitDisplay();
  _writeScreenBuffer(0x24, black_value); // set black/white
  _writeScreenBuffer(0x26, color_value); // set red/white
  _initial_write = false; // initial full screen buffer clean done
}

void GxEPD2_420c_GDEY042Z98::_writeScreenBuffer(uint8_t command, uint8_t value)
{
  _setPartialRamArea(0, 0, WIDTH, HEIGHT);
  _writeCommand(command);
  _startTransfer();
  for (uint32_t i = 0; i < uint32_t(WIDTH) * uint32_t(HEIGHT) / 8; i++)
  {
    _transfer(value);
  }
  _endTransfer();
}

void GxEPD2_420c_GDEY042Z98::writeImage(const uint8_t bitmap[], int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  _writeScreenBuffer(0x26, 0xFF); // set red/white
  _writeImage(0x24, bitmap, x, y, w, h, invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::_writeImage(uint8_t command, const uint8_t bitmap[], int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  if (_initial_write) writeScreenBuffer(); // initial full screen buffer clean
  delay(1); // yield() to avoid WDT on ESP8266 and ESP32
  uint16_t wb = (w + 7) / 8; // width bytes, bitmaps are padded
  x -= x % 8; // byte boundary
  w = wb * 8; // byte boundary
  int16_t x1 = x < 0 ? 0 : x; // limit
  int16_t y1 = y < 0 ? 0 : y; // limit
  int16_t w1 = x + w < int16_t(WIDTH) ? w : int16_t(WIDTH) - x; // limit
  int16_t h1 = y + h < int16_t(HEIGHT) ? h : int16_t(HEIGHT) - y; // limit
  int16_t dx = x1 - x;
  int16_t dy = y1 - y;
  w1 -= dx;
  h1 -= dy;
  if ((w1 <= 0) || (h1 <= 0)) return;
  if (!_init_display_done) _InitDisplay();
  _setPartialRamArea(x1, y1, w1, h1);
  _writeCommand(command);
  _startTransfer();
  for (int16_t i = 0; i < h1; i++)
  {
    for (int16_t j = 0; j < w1 / 8; j++)
    {
      uint8_t data;
      // use wb, h of bitmap for index!
      uint32_t idx = mirror_y ? j + dx / 8 + uint32_t((h - 1 - (i + dy))) * wb : j + dx / 8 + uint32_t(i + dy) * wb;
      if (pgm)
      {
#if defined(__AVR) || defined(ESP8266) || defined(ESP32)
        data = pgm_read_byte(&bitmap[idx]);
#else
        data = bitmap[idx];
#endif
      }
      else
      {
        data = bitmap[idx];
      }
      if (invert) data = ~data;
      _transfer(data);
    }
  }
  _endTransfer();
  delay(1); // yield() to avoid WDT on ESP8266 and ESP32
}

void GxEPD2_420c_GDEY042Z98::writeImageToPrevious(const uint8_t bitmap[], int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  _writeImage(0x26, bitmap, x, y, w, h, invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::writeImageToCurrent(const uint8_t bitmap[], int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  _writeImage(0x24, bitmap, x, y, w, h, invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::writeImagePart(const uint8_t bitmap[], int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  _writeImagePart(0x24, bitmap, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::_writeImagePart(uint8_t command, const uint8_t bitmap[], int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  if (_initial_write) writeScreenBuffer(); // initial full screen buffer clean
  delay(1); // yield() to avoid WDT on ESP8266 and ESP32
  if ((w_bitmap < 0) || (h_bitmap < 0) || (w < 0) || (h < 0)) return;
  if ((x_part < 0) || (x_part >= w_bitmap)) return;
  if ((y_part < 0) || (y_part >= h_bitmap)) return;
  uint16_t wb_bitmap = (w_bitmap + 7) / 8; // width bytes, bitmaps are padded
  x_part -= x_part % 8; // byte boundary
  w = w_bitmap - x_part < w ? w_bitmap - x_part : w; // limit
  h = h_bitmap - y_part < h ? h_bitmap - y_part : h; // limit
  x -= x % 8; // byte boundary
  w = 8 * ((w + 7) / 8); // byte boundary, bitmaps are padded
  int16_t x1 = x < 0 ? 0 : x; // limit
  int16_t y1 = y < 0 ? 0 : y; // limit
  int16_t w1 = x + w < int16_t(WIDTH) ? w : int16_t(WIDTH) - x; // limit
  int16_t h1 = y + h < int16_t(HEIGHT) ? h : int16_t(HEIGHT) - y; // limit
  int16_t dx = x1 - x;
  int16_t dy = y1 - y;
  w1 -= dx;
  h1 -= dy;
  if ((w1 <= 0) || (h1 <= 0)) return;
  if (!_init_display_done) _InitDisplay();
  _setPartialRamArea(x1, y1, w1, h1);
  _writeCommand(command);
  _startTransfer();
  for (int16_t i = 0; i < h1; i++)
  {
    for (int16_t j = 0; j < w1 / 8; j++)
    {
      uint8_t data;
      // use wb_bitmap, h_bitmap of bitmap for index!
      uint32_t idx = mirror_y ? x_part / 8 + j + dx / 8 + uint32_t((h_bitmap - 1 - (y_part + i + dy))) * wb_bitmap : x_part / 8 + j + dx / 8 + uint32_t(y_part + i + dy) * wb_bitmap;
      if (pgm)
      {
#if defined(__AVR) || defined(ESP8266) || defined(ESP32)
        data = pgm_read_byte(&bitmap[idx]);
#else
        data = bitmap[idx];
#endif
      }
      else
      {
        data = bitmap[idx];
      }
      if (invert) data = ~data;
      _transfer(data);
    }
  }
  _endTransfer();
  delay(1); // yield() to avoid WDT on ESP8266 and ESP32
}

void GxEPD2_420c_GDEY042Z98::writeImage(const uint8_t* black, const uint8_t* color, int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  if (black) _writeImage(0x24, black, x, y, w, h, invert, mirror_y, pgm);
  if (color) _writeImage(0x26, color, x, y, w, h, !invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::writeImagePart(const uint8_t* black, const uint8_t* color, int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  if (black) _writeImagePart(0x24, black, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, invert, mirror_y, pgm);
  if (color) _writeImagePart(0x26, color, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, !invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::writeImagePartToPrevious(const uint8_t* black, int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  _writeImagePart(0x26, black, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::writeImagePartToCurrent(const uint8_t* black, int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  _writeImagePart(0x24, black, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, invert, mirror_y, pgm);
}

void GxEPD2_420c_GDEY042Z98::writeNative(const uint8_t* data1, const uint8_t* data2, int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  if (data1)
  {
    writeImage(data1, x, y, w, h, invert, mirror_y, pgm);
  }
}

void GxEPD2_420c_GDEY042Z98::drawImage(const uint8_t bitmap[], int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  writeImage(bitmap, x, y, w, h, invert, mirror_y, pgm);
  refresh(x, y, w, h);
}

void GxEPD2_420c_GDEY042Z98::drawImagePart(const uint8_t bitmap[], int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  writeImagePart(bitmap, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, invert, mirror_y, pgm);
  refresh(x, y, w, h);
}

void GxEPD2_420c_GDEY042Z98::drawImage(const uint8_t* black, const uint8_t* color, int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  writeImage(black, color, x, y, w, h, invert, mirror_y, pgm);
  refresh(x, y, w, h);
}

void GxEPD2_420c_GDEY042Z98::drawImagePart(const uint8_t* black, const uint8_t* color, int16_t x_part, int16_t y_part, int16_t w_bitmap, int16_t h_bitmap,
    int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  writeImagePart(black, color, x_part, y_part, w_bitmap, h_bitmap, x, y, w, h, invert, mirror_y, pgm);
  refresh(x, y, w, h);
}

void GxEPD2_420c_GDEY042Z98::drawNative(const uint8_t* data1, const uint8_t* data2, int16_t x, int16_t y, int16_t w, int16_t h, bool invert, bool mirror_y, bool pgm)
{
  writeNative(data1, data2, x, y, w, h, invert, mirror_y, pgm);
  refresh(x, y, w, h);
}

void GxEPD2_420c_GDEY042Z98::refresh(bool partial_update_mode)
{
  _Update_Full(); // always uses full window refresh
}

void GxEPD2_420c_GDEY042Z98::refresh(int16_t x, int16_t y, int16_t w, int16_t h)
{
  _Update_Full(); // always uses full window refresh
}

void GxEPD2_420c_GDEY042Z98::powerOff()
{
  _PowerOff();
}

void GxEPD2_420c_GDEY042Z98::hibernate()
{
  _PowerOff();
  if (_rst >= 0)
  {
    _writeCommand(0x10); // deep sleep
    _writeData(0x11);    // deep sleep
    _hibernating = true;
    _init_display_done = false;
  }
}

void GxEPD2_420c_GDEY042Z98::_setPartialRamArea(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
  _writeCommand(0x11); // set ram entry mode
  _writeData(0x03);    // x increase, y increase : normal mode
  _writeCommand(0x44);
  _writeData(x / 8);
  _writeData((x + w - 1) / 8);
  _writeCommand(0x45);
  _writeData(y % 256);
  _writeData(y / 256);
  _writeData((y + h - 1) % 256);
  _writeData((y + h - 1) / 256);
  _writeCommand(0x4e);
  _writeData(x / 8);
  _writeCommand(0x4f);
  _writeData(y % 256);
  _writeData(y / 256);
}

void GxEPD2_420c_GDEY042Z98::_PowerOn()
{
  if (!_power_is_on)
  {
    _writeCommand(0x22);
    _writeData(0xc0);
    _writeCommand(0x20);
    _waitWhileBusy("_PowerOn", power_on_time);
  }
  _power_is_on = true;
}

void GxEPD2_420c_GDEY042Z98::_PowerOff()
{
  if (_power_is_on)
  {
    _writeCommand(0x22);
    _writeData(0xc3);
    _writeCommand(0x20);
    _waitWhileBusy("_PowerOff", power_off_time);
  }
  _power_is_on = false;
}

void GxEPD2_420c_GDEY042Z98::_InitDisplay()
{
  if (_hibernating) _reset();
  _writeCommand(0x12); // SWRESET
  delay(10);           // 4ms meaured
  //_waitWhileBusy("_InitDisplay", power_off_time);
  _writeCommand(0x01); //Driver output control
  _writeData((HEIGHT - 1) % 256);
  _writeData((HEIGHT - 1) / 256);
  _writeData(0x00);
  _writeCommand(0x3C); //BorderWavefrom
  _writeData(0x05);
  _writeCommand(0x18); //Read built-in temperature sensor
  _writeData(0x80);
  _setPartialRamArea(0, 0, WIDTH, HEIGHT);
  _init_display_done = true;
}

void GxEPD2_420c_GDEY042Z98::_Update_Full()
{
  if (_use_fast_update)
  {
    _writeCommand(0x1A); // Write to temperature register
    _writeData(0x5a);    // 90
    _writeData(0x00);
    _writeCommand(0x22); // Display Update Sequence Options
    _writeData(0x91);    // Load LUT for temperature value
    _writeCommand(0x20); // Master Activation
    delay(2);            // less than 1 ms measured
    _writeCommand(0x22); // Display Update Sequence Options
    _writeData(0xC7);    //
    _writeCommand(0x20); // Master Activation
    _waitWhileBusy("_Update_Fast", full_refresh_time);
  }
  else
  {
    _writeCommand(0x22); // Display Update Sequence Options
    _writeData(0xF7);    //
    _writeCommand(0x20); // Master Activation
    _waitWhileBusy("_Update_Full", full_refresh_time);
  }
  _power_is_on = false;
}

void GxEPD2_420c_GDEY042Z98::refresh_bw(int16_t x, int16_t y, int16_t w, int16_t h)
{
  x -= x % 8; // byte boundary
  w -= w % 8; // byte boundary
  int16_t x1 = x < 0 ? 0 : x; // limit
  int16_t y1 = y < 0 ? 0 : y; // limit
  int16_t w1 = x + w < int16_t(WIDTH) ? w : int16_t(WIDTH) - x; // limit
  int16_t h1 = y + h < int16_t(HEIGHT) ? h : int16_t(HEIGHT) - y; // limit
  w1 -= x1 - x;
  h1 -= y1 - y;
  // 确保电源已打开（之前全刷后可能 powerOff 了）
  _PowerOn();
  // 设置边界波形和显示控制（局部刷新必须）
  _writeCommand(0x3C); // BorderWavefrom
  _writeData(0x80);    // 局部模式
  _writeCommand(0x21); // Display Control
  _writeData(0x80);    // 局部模式
  _writeData(0x00);
  // ★★★ SSD1619A 76字节LUT ★★★
  // 第一部分(字节0~34): 电压设置, 每字节打包4个2bit相位值
  //   bits[7:6]=PhaseA, bits[5:4]=PhaseB, bits[3:2]=PhaseC, bits[1:0]=PhaseD
  //   00=VSS 01=VSH1(驱黑) 10=VSL(驱白) 11=VSH2
  // 第二部分(字节35~69): 时序, 每组5字节=TP[A] TP[B] TP[C] TP[D] RP[n]
  // 第三部分(字节70~75): 驱动参数, 写入0x03/0x04/0x3A/0x3B
  static const uint8_t lut_partial_ssd1619a[76] = {
    // ===== 电压设置 (0~34) =====
    // ★来自esphome参考代码的正确映射★
    // LUT0=BB(黑→黑) VSS不驱动, LUT1=BW(黑→白) VSL驱白
    // LUT2=WB(白→黑) VSH1驱黑, LUT3=WW(白→白) VSS不驱动
    // LUT0(BB): VSS
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    // LUT1(BW): VSL(驱白)
    0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    // LUT2(WB): VSH1(驱黑)
    0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    // LUT3(WW): VSS
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    // LUT4(VCOM):
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    // ===== 时序设置 (35~69) =====
    0x1E, 0x00, 0x00, 0x00, 0x00, // Group0: A相30帧, BCD跳过, RP=0(执行1次)
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00,

    // ===== 驱动参数 (70~75) =====
    0x17, // VGH = 20V  → 0x03
    0x41, // VSH1 = 15V → 0x04 byte1
    0xA8, // VSH2 = 5V  → 0x04 byte2
    0x32, // VSL = -15V → 0x04 byte3
    0x2C, // 空白行44  → 0x3A
    0x0A, // 栅极行宽  → 0x3B
  };
  // 写前70字节到LUT寄存器0x32
  _writeCommand(0x32);
  for (uint16_t i = 0; i < 70; i++) {
    _writeData(lut_partial_ssd1619a[i]);
  }
  // 写驱动参数到各自寄存器
  _writeCommand(0x03); _writeData(lut_partial_ssd1619a[70]);  // VGH
  _writeCommand(0x04);
  _writeData(lut_partial_ssd1619a[71]);  // VSH1
  _writeData(lut_partial_ssd1619a[72]);  // VSH2
  _writeData(lut_partial_ssd1619a[73]);  // VSL
  _writeCommand(0x3A); _writeData(lut_partial_ssd1619a[74]);  // 空白行
  _writeCommand(0x3B); _writeData(lut_partial_ssd1619a[75]);  // 栅极行宽
  // VCOM电压设置
  _writeCommand(0x2C);
  _writeData(0x26);
  // ★★★ 不再写0x26(红色/上一帧RAM) ★★★
  // nextPageBW() 已经在外面管理了:
  //   writeImageToCurrent(0x24) → refresh_bw(差分对比) → writeImageToPrevious(0x26) → writeImageToCurrent(0x24)
  // 如果在里面清0x26，会破坏差分机制导致新内容画不上去
  // 执行黑白局部刷新
  _setPartialRamArea(x1, y1, w1, h1);
  _writeCommand(0x22);
  _writeData(0xDF);    // SSD1619A 黑白局刷, bit4=1加载自定义LUT
  _writeCommand(0x20);
  _waitWhileBusy("refresh_bw", partial_refresh_time);
}
