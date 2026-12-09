// present.h - copying the work surface to the screen; trig and circle tables (0x40ea10-0x40ef19).

#ifndef PRESENT_H
#define PRESENT_H

extern int g_nCos1024[361];         // 0x442208  entry 360 repeats entry 0
extern int g_nTan1024[361];         // 0x4427b0
extern int g_nSin1024[361];         // 0x442d58
extern int g_nCircle[524];          // 0x487998  symmetric profile, centre between 261 and 262

void BuildTrigTables(void);                                         // 0x40ea10
void PresentRect(int x, int y, int w, int h, int sx, int sy);       // 0x40ead0  x,y in screen coordinates
void PresentScreen(void);                                           // 0x40ec90  (0x40ecf0 is a jump to it)
void PresentShake(void);                                            // 0x40ed00
void PresentArea(int left, int top, int right, int bottom);         // 0x40edf0
void BuildCircleTable(void);                                        // 0x40ee80

#endif
