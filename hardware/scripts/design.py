"""The circuit as data. Frame: mm, front view, origin at the centre screw, +x right, +y toward the bumpers."""
F='F'; B='B'; JACKROT=90; SYNCROT=0
P={}   # ref -> dict(value, fp, nets{pad:net}, pos(x,y,rot,side) or near, group, note)
def add(ref,value,fp,nets,pos=None,near=None,g='',note='',mpn=''): P[ref]=dict(value=value,fp=fp,nets={str(k):v for k,v in nets.items()},pos=pos,near=near,group=g,note=note,mpn=mpn)
R='Resistor_SMD:R_0402_1005Metric'; C='Capacitor_SMD:C_0402_1005Metric'; C6='Capacitor_SMD:C_0603_1608Metric'; C8='Capacitor_SMD:C_0805_2012Metric'
rn=[0]; cn=[0]
def r(v,a,b,near,g): rn[0]+=1; add(f'R{rn[0]}',v,R,{1:a,2:b},near=near,g=g)
def c(v,a,near,g,fp=C,b='GND'): cn[0]+=1; add(f'C{cn[0]}',v,fp,{1:a,2:b},near=near,g=g)

# ---------- USB-C ----------
g='USB-C'
add('J1','USB4800','lib:USB4800_DRAFT',{'A1':'GND','B12':'GND','A12':'GND','B1':'GND','A4':'VBUS','B9':'VBUS','A9':'VBUS','B4':'VBUS','A5':'CC1','B5':'CC2','A6':'USB_DP','B6':'USB_DP','A7':'USB_DM','B7':'USB_DM','S1':'GND'},pos=(6.9,38.0,0,F),g=g,mpn='GCT USB4800-03-A',note='Draft footprint: replace with GCT\'s own before ordering')
add('U1','USBLC6-2SC6','Package_TO_SOT_SMD:SOT-23-6',{1:'USB_DP',6:'DP',3:'USB_DM',4:'DM',2:'GND',5:'VBUS'},pos=(6.9,34.3,0,B),g=g,mpn='USBLC6-2SC6')
r('5.1k','CC1','GND',('J1','A5'),g); r('5.1k','CC2','GND',('J1','B5'),g)
add('F1','1.1A PTC','Fuse:Fuse_1206_3216Metric',{1:'VBUS',2:'VUSB'},pos=(25.0,28.4,0,B),g=g,mpn='Littelfuse 1206L110TH')
c('10uF 10V','VUSB',('F1','2'),g,C8)

# ---------- Power ----------
g='Battery and power'
add('J2','2x AA contacts','lib:BATT_PADS',{1:'BATT_IN',2:'GND'},pos=(0,10,0,B),g=g)
add('F2','1.5A PTC','Fuse:Fuse_1206_3216Metric',{1:'BATT_IN',2:'BATT_F'},pos=(-11,11.5,90,B),g=g,mpn='Littelfuse 1206L150TH')
add('Q1','DMG2305UX','Package_TO_SOT_SMD:SOT-23',{1:'QB_G',2:'VBAT',3:'BATT_F'},pos=(-14.5,14,0,B),g=g,mpn='DMG2305UX-7',note='Blocks a pack fitted backwards')
r('100k','QB_G','GND',('Q1','1'),g)
add('U2','TPS2116','Package_TO_SOT_SMD:SOT-583-8',{1:'GND',2:'VSYS',3:'VUSB',4:'MUX_PR1',5:'VUSB',6:'VBAT',7:'VSYS',8:'USB_PRESENT'},pos=(35,38,0,B),g=g,mpn='TPS2116DRLR',note='Picks USB over battery and blocks current back into the cells')
r('220k','VUSB','MUX_PR1',('U2','4'),g); r('100k','MUX_PR1','GND',('U2','4'),g); r('100k','3V3','USB_PRESENT',('U2','8'),g)
c('1uF','VBAT',('U2','6'),g); c('1uF','VUSB',('U2','3'),g); c('22uF 10V','VSYS',('U2','2'),g,C8)
add('U3','TPS63001','Package_SON:Texas_S-PVSON-N10',{1:'3V3',2:'BB_L2',3:'GND',4:'BB_L1',5:'VSYS',6:'VSYS',7:'GND',8:'BB_VINA',9:'GND',10:'3V3',11:'GND'},pos=(42,33,0,B),g=g,mpn='TPS63001DRCR')
add('L1','2.2uH','Inductor_SMD:L_Coilcraft_XAL4020-XXX',{1:'BB_L1',2:'BB_L2'},pos=(42,38.6,0,B),g=g,mpn='XAL4020-222MEB')
r('100','VSYS','BB_VINA',('U3','8'),g); c('100nF','BB_VINA',('U3','8'),g)
c('10uF 10V','VSYS',('U3','5'),g,C8); c('10uF 10V','VSYS',('U3','5'),g,C8); c('22uF 6.3V','3V3',('U3','1'),g,C8); c('22uF 6.3V','3V3',('U3','1'),g,C8)
add('U4','TPS61023','Package_TO_SOT_SMD:SOT-563',{1:'LED_FB',2:'LED_EN',3:'VSYS',4:'GND',5:'LED_SW',6:'5V_LED'},pos=(30,31.5,0,B),g=g,mpn='TPS61023DRLR',note='5 V for the LED ring; off cuts the ring completely')
add('L2','1uH','Inductor_SMD:L_Coilcraft_XAL4020-XXX',{1:'VSYS',2:'LED_SW'},pos=(24.5,33.2,90,B),g=g,mpn='XAL4020-102MEB')
r('732k','5V_LED','LED_FB',('U4','1'),g); r('100k','LED_FB','GND',('U4','1'),g); r('100k','LED_EN','GND',('U4','2'),g)
c('10uF 10V','VSYS',('U4','3'),g,C8); c('22uF 10V','5V_LED',('U4','6'),g,C8); c('22uF 10V','5V_LED',('U4','6'),g,C8)

# ---------- Processor ----------
g='Processor'
esp={1:'GND',2:'3V3',3:'EN',40:'GND',41:'GND',
 39:'I2C_SDA',38:'I2C_SCL',4:'BTN_LATCH',5:'BTN_CLK',6:'BTN_DATA',7:'LCD_SCK',12:'LCD_BL_N',17:'I2S_DIN',18:'ADC_CS',19:'ADC_MOSI',20:'ADC_SCK',21:'ADC_MISO',22:'GUIDE',
 8:'LCD_MOSI',9:'LCD_CS',10:'LCD_DC',11:'LCD_RST',13:'DM',14:'DP',23:'I2S_DOUT',28:'USB_PRESENT',31:'I2S_MCLK',32:'I2S_BCLK',33:'I2S_LRCK',34:'RUMBLE_BIG',35:'RUMBLE_SMALL',24:'LED_EN',25:'LED_DATA',27:'BOOT',36:'RXD',37:'TXD'}
add('U5','ESP32-S3-WROOM-1-N8','RF_Module:ESP32-S3-WROOM-1',esp,pos=(41.95,8.5,90,B),g=g,mpn='ESP32-S3-WROOM-1-N8',note='Not an R8 part: those lose GPIO 35-37')
r('10k','3V3','EN',('U5','3'),g); c('1uF','EN',('U5','3'),g); c('10uF 10V','3V3',('U5','2'),g,C8); c('100nF','3V3',('U5','2'),g); r('10k','3V3','BOOT',('U5','27'),g)
add('SW1','RESET','Button_Switch_SMD:SW_SPST_B3U-1000P',{1:'EN',2:'GND'},pos=(-13,29.5,0,B),g=g,mpn='B3U-1000P')
add('SW2','BOOT','Button_Switch_SMD:SW_SPST_B3U-1000P',{1:'BOOT',2:'GND'},pos=(-13,24.5,0,B),g=g,mpn='B3U-1000P')
add('J3','UART','lib:TP4',{1:'3V3',2:'TXD',3:'RXD',4:'GND'},pos=(-14.8,36.1,0,B),g=g)

# ---------- Sticks, triggers, ADC ----------
g='Sticks, triggers and ADC'
add('U6','MCP3208','Package_SO:SOIC-16_3.9x9.9mm_P1.27mm',{1:'LX',2:'LY',3:'RX',4:'RY',5:'LT',6:'RT',7:'VBAT_SENSE',8:'GND',9:'GND',10:'ADC_CS',11:'ADC_MOSI',12:'ADC_MISO',13:'ADC_SCK',14:'GND',15:'3V3A',16:'3V3A'},pos=(0.5,26.2,90,B),g=g,mpn='MCP3208-CI/SL')
add('FB1','600R bead','Inductor_SMD:L_0603_1608Metric',{1:'3V3',2:'3V3A'},near=('U6','16'),g=g,mpn='BLM18KG601SN1D')
c('10uF','3V3A',('U6','15'),g,C6); c('100nF','3V3A',('U6','16'),g)
st=lambda x,y,sw:{'A11':'3V3A','A12':x,'A13':'GND','B11':'3V3A','B12':y,'B13':'GND','A1':sw,'C1':sw,'B1':'GND','D1':'GND'}
add('J4','Left stick (TMR)','lib:STICK_RKJXV',st('LX','LY','BTN_L3'),pos=(-41.94,29.96,0,F),g=g,mpn='13 mm TMR stick, RKJXV pin pattern')
add('J5','Right stick (TMR)','lib:STICK_RKJXV',st('RY','RX','BTN_R3'),pos=(20.01,4.92,90,F),g=g,mpn='13 mm TMR stick, RKJXV pin pattern')
for n in('LX','LY','RX','RY'): c('10nF',n,('U6',{'LX':'1','LY':'2','RX':'3','RY':'4'}[n]),g)
add('J6','Left trigger','Connector_JST:JST_PH_B3B-PH-SM4-TB_1x03-1MP_P2.00mm_Vertical',{1:'3V3A',2:'LT_IN',3:'GND'},pos=(-50.5,13,90,B),g=g,mpn='B3B-PH-SM4-TB')
add('J7','Right trigger','Connector_JST:JST_PH_B3B-PH-SM4-TB_1x03-1MP_P2.00mm_Vertical',{1:'3V3A',2:'RT_IN',3:'GND'},pos=(49.6,36.8,90,B),g=g,mpn='B3B-PH-SM4-TB')
r('1k','LT_IN','LT',('U6','5'),g); r('1k','RT_IN','RT',('U6','6'),g); c('100nF','LT',('U6','5'),g); c('100nF','RT',('U6','6'),g)
r('100k','VBAT','VBAT_SENSE',('U6','7'),g); r('100k','VBAT_SENSE','GND',('U6','7'),g); c('100nF','VBAT_SENSE',('U6','7'),g)

# ---------- Buttons ----------
g='Buttons'
pad=lambda ref,n,x,y,s: add(ref,n,f'lib:BTN_{s}',{1:n,2:'GND'},pos=(x,y,0,F),g=g)
pad('S1','BTN_A',42.11,18.76,'70'); pad('S2','BTN_B',53.0,30.02,'70'); pad('S3','BTN_X',30.84,29.99,'70'); pad('S4','BTN_Y',42.08,41.27,'70')
pad('S5','BTN_UP',-21.9,15.85,'60'); pad('S6','BTN_DOWN',-21.9,-5.8,'60'); pad('S7','BTN_LEFT',-32.9,4.91,'60'); pad('S8','BTN_RIGHT',-11.0,4.91,'60')
pad('S9','BTN_BACK',-15.26,29.01,'45'); pad('S10','BTN_START',15.29,29.06,'45'); pad('S11','GUIDE',0.04,29.02,'45')
tact='Button_Switch_THT:SW_Tactile_SPST_Angled_PTS645Vx39-2LFS'
add('SW3','BTN_LB',tact,{1:'BTN_LB',2:'GND'},pos=(-33.25,43.35,0,F),g=g,mpn='PTS645VL39-2 LFS'); add('SW4','BTN_RB',tact,{1:'BTN_RB',2:'GND'},pos=(28.75,43.15,0,F),g=g,mpn='PTS645VL39-2 LFS')
add('SW5','BTN_SYNC','Button_Switch_SMD:SW_SPST_B3U-3000P',{1:'BTN_SYNC',2:'GND'},pos=(5.5,-12.0,SYNCROT,B),g=g,mpn='B3U-3000P')
def sr(ref,ins,ds,q,x,y,rot):
    pins=[11,12,13,14,3,4,5,6]; n={1:'BTN_LATCH',2:'BTN_CLK',8:'GND',9:q,10:ds,15:'GND',16:'3V3'}; n.update({p:i for p,i in zip(pins,ins)}); add(ref,'74HC165','Package_SO:TSSOP-16_4.4x5mm_P0.65mm',n,pos=(x,y,rot,B),g=g,mpn='74HC165PW'); c('100nF','3V3',(ref,'16'),g)
sr('U7',['BTN_LEFT','BTN_UP','BTN_DOWN','BTN_RIGHT','BTN_L3','BTN_LB','BTN_BACK','BTN_SYNC'],'GND','BTN_CHAIN',-26,24.5,0)
sr('U8',['BTN_A','BTN_B','BTN_X','BTN_Y','BTN_RB','BTN_START','BTN_R3','GND'],'BTN_CHAIN','BTN_DATA',35.5,22.5,0)
def rarr(ref,nets,near): add(ref,'4x10k','Resistor_SMD:R_Array_Convex_4x0603',{**{i+1:nets[i] for i in range(4)},**{8-i:'3V3' for i in range(4)}},near=near,g=g,mpn='CAY16-103J4LF')
rarr('RN1',['BTN_LEFT','BTN_UP','BTN_DOWN','BTN_RIGHT'],('U7','11')); rarr('RN2',['BTN_L3','BTN_LB','BTN_BACK','BTN_SYNC'],('U7','4'))
rarr('RN3',['BTN_A','BTN_B','BTN_X','BTN_Y'],('U8','11')); rarr('RN4',['BTN_RB','BTN_START','BTN_R3','GUIDE'],('U8','4'))

# ---------- LED ring ----------
import math
g='LED ring'; rad=7.6
r('330','LED_DATA','LED_D0',('D1','3'),g)
for i in range(12):
    a=math.radians(90-15-30*i); add(f'D{i+1}','WS2812C-2020','LED_SMD:LED_WS2812B-2020_PLCC4_2.0x2.0mm',{1:f'LED_D{i+1}' if i<11 else 'LED_END',2:'GND',3:f'LED_D{i}',4:'5V_LED'},pos=(0.04+rad*math.cos(a),29.02+rad*math.sin(a),math.degrees(a)+90,F),g=g,mpn='WS2812C-2020')
    if i%2==0: c('100nF 16V','5V_LED',(f'D{i+1}','4'),g)

# ---------- Rumble ----------
g='Rumble'
for i,(n,gx,gy,px,py) in enumerate((('BIG',-41.8,14,-46,5),('SMALL',26.5,-7.6,31.4,-11))):
    q=f'Q{i+2}'; add(q,'AO3400A','Package_TO_SOT_SMD:SOT-23',{1:f'MOT_{n}_G',2:'GND',3:f'MOT_{n}_N'},pos=(gx,gy,0,B),g=g,mpn='AO3400A')
    r('100',f'RUMBLE_{n}',f'MOT_{n}_G',(q,'1'),g); r('100k',f'MOT_{n}_G','GND',(q,'1'),g)
    add(f'DM{i+1}','B5819W','Diode_SMD:D_SOD-123',{1:'VSYS',2:f'MOT_{n}_N'},near=(q,'3'),g=g,mpn='B5819W'); add(f'J{8+i}',f'Motor {n.lower()}','lib:WIRE2',{1:'VSYS',2:f'MOT_{n}_N'},pos=(px,py,0,B),g=g)

# ---------- Screen ----------
g='Screen'
add('J10','0.96in LCD, 8-pin','Connector_FFC-FPC:Hirose_FH12-8S-0.5SH_1x08-1MP_P0.50mm_Horizontal',{1:'LCD_LEDA',2:'GND',3:'LCD_RST',4:'LCD_DC',5:'LCD_MOSI',6:'LCD_SCK',7:'3V3',8:'LCD_CS','MP':'GND'},pos=(-5.6,40.7,180,F),g=g,mpn='FH12-8S-0.5SH(55)',note='Pin order from two 0.96in panel data sheets; check yours')
add('Q4','DMG2305UX','Package_TO_SOT_SMD:SOT-23',{1:'LCD_BL_N',2:'3V3',3:'LCD_BL'},pos=(-5.5,40.5,0,B),g=g,mpn='DMG2305UX-7')
r('100k','3V3','LCD_BL_N',('Q4','1'),g); r('15','LCD_BL','LCD_LEDA',('Q4','3'),g); c('1uF','3V3',('J10','7'),g)

# ---------- Audio ----------
g='Audio'
add('U9','SGTL5000','Package_DFN_QFN:QFN-32-1EP_5x5mm_P0.5mm_EP3.6x3.6mm',{1:'GND',2:'HP_R',3:'GND',5:'3V3A',6:'HP_L',7:'GND',10:'VAG',15:'MIC_IN',16:'MIC_BIAS',18:'CPFILT',20:'3V3',21:'I2S_MCLK',23:'I2S_LRCK',24:'I2S_BCLK',25:'I2S_DIN',26:'I2S_DOUT',27:'I2C_SDA',29:'I2C_SCL',30:'1V8',31:'GND',32:'GND',33:'GND'},pos=(-29.5,-7.5,0,B),g=g,mpn='SGTL5000XNAA3')
add('U10','AP2112K-1.8','Package_TO_SOT_SMD:SOT-23-5',{1:'3V3',2:'GND',3:'3V3',5:'1V8'},pos=(-36.5,-1,0,B),g=g,mpn='AP2112K-1.8TRG1')
c('1uF','3V3',('U10','1'),g); c('1uF','1V8',('U10','5'),g); c('100nF','1V8',('U9','30'),g); c('100nF','3V3A',('U9','5'),g); c('100nF','3V3',('U9','20'),g); c('100nF','VAG',('U9','10'),g); c('DNP (100nF)','CPFILT',('U9','18'),g)
c('100uF 6.3V','HP_L',('U9','6'),g,'Capacitor_SMD:C_1206_3216Metric','JACK_L'); c('100uF 6.3V','HP_R',('U9','2'),g,'Capacitor_SMD:C_1206_3216Metric','JACK_R')
r('47k','JACK_L','GND',('J11','T'),g); r('47k','JACK_R','GND',('J11','R1'),g)
c('1uF','MIC_IN',('U9','15'),g,C,'JACK_MIC'); r('2.2k','MIC_BIAS','JACK_MIC',('U9','16'),g); r('4.7k','3V3','I2C_SDA',('U9','27'),g); r('4.7k','3V3','I2C_SCL',('U9','29'),g)
add('J11','3.5mm TRRS','Connector_Audio:Jack_3.5mm_PJ320D_Horizontal',{'T':'JACK_L','R1':'JACK_R','R2':'GND','S':'JACK_MIC'},pos=(-5.5,-9.775,JACKROT,B),g=g,mpn='PJ-320D',note='CTIA order: tip L, ring R, ring GND, sleeve mic')

OUTLINE=[(-55.8,33.3),(-50.9,46.6),(-26.06,45.7),('U',-21.54,41.12,4.5),(-17.04,42.9),(-12.4,42.9),(-12.4,45.0),(12.4,45.0),(12.4,42.9),(17.08,42.9),('U',21.58,41.12,4.5),(26.06,45.7),(50.9,46.6),(57.5,32.9),(55.1,0),(36,-5.9),(35.4,-13.8),(-0.6,-13.8),(-0.6,-14.6),(-4.6,-14.6),('U',-5.5,-14.4,0.9),(-6.4,-14.6),(-10.4,-14.6),(-10.4,-13.8),(-35.2,-13.8),(-35.3,-5.7),(-54.5,.6)]
HOLES=[(0,0,5.0),(-8.56,20.42,2.2),(8.64,20.42,2.2)]
BACK_KEEPOUT=[(-8.56,20.42,1.6),(8.64,20.42,1.6),(0,0,4.6),(20,5,3.9),(-27.3,17.3,1.8),(-7.3,17.3,1.8),(-33,5,1.8),(-11,5,1.8),(-22,-6,1.8),(-21.54,41.12,5),(21.58,41.12,5),(14.5,45,1.6),(-14.5,45,1.6)]
