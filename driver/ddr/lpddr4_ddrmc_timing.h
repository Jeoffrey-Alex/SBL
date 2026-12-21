//55
#include "ddrmc_init.h"
    #define D_DDRMC_LP4_PORT0_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT0_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT0_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT1_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT1_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT1_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT2_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT2_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT2_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT3_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT3_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT3_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT4_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT4_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT4_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT5_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT5_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT5_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT6_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT6_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT6_CFG2_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT7_CFG0_DATA                      0x01000202        
    #define D_DDRMC_LP4_PORT7_CFG1_DATA                      0x00000000        
    #define D_DDRMC_LP4_PORT7_CFG2_DATA                      0x00000000    
    #define D_DDRMC_LP4_CFG0_DATA                            0x00030000
    #define D_DDRMC_LP4_CFG1_DATA                            0x00020104
    #define D_DDRMC_LP4_CFG2_DATA                            0x00401452
    #define D_DDRMC_LP4_CFG3_DATA                            0x00000000
    #define D_DDRMC_LP4_CFG4_DATA                            0x00000000
    #define D_DDRMC_LP4_CFG5_DATA                            0x00000000
    #define D_DDRMC_LP4_CFG6_DATA                            0x00000010
    #define D_DDRMC_LP4_CFG7_DATA                            0x04000000
    #define D_DDRMC_LP4_CFG8_DATA                            0x00000000
    #define D_DDRMC_LP4_CFG9_DATA                            0x00000800
    #define D_DDRMC_LP4_CFG10_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG11_DATA                           0x0000c0c0
    #define D_DDRMC_LP4_CFG12_DATA                           0x00003030
    #define D_DDRMC_LP4_CFG13_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG14_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG15_DATA                           0x08000040
    #define D_DDRMC_LP4_CFG16_DATA                           0x00ff0000
    #define D_DDRMC_LP4_CFG17_DATA                           0xffffffff
    #define D_DDRMC_LP4_CFG18_DATA                           0xffffffff
    #define D_DDRMC_LP4_CFG19_DATA                           0x00000000   
    #define D_DDRMC_LP4_CFG21_DATA                           0x00640000
    #define D_DDRMC_LP4_CFG22_DATA                           0x0000f800
    #define D_DDRMC_LP4_CFG23_DATA                           0x3c3c3c3c
    #define D_DDRMC_LP4_CFG24_DATA                           0x3c3c3c3c
    #define D_DDRMC_LP4_CFG25_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG26_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG27_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG28_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG29_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG30_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG31_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG32_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG33_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG34_DATA                           0x00000000
    #define D_DDRMC_LP4_CFG35_DATA                           0x00000000

///**************************************LPDDR4 DDRMC TMG**************************************/
////2133
#define     DDRMC_LPDDR4_2133_MR0		    0x00000000
#define     DDRMC_LPDDR4_2133_MR1		    0x00000074 //nWR=40
#define     DDRMC_LPDDR4_2133_MR2		    0x0000003f //WL=18 RL=36
#define     DDRMC_LPDDR4_2133_MR3	        0x00000030 //PDDS=40 PU-CAL=VDDQ/3
#define     DDRMC_LPDDR4_2133_MR4	        0x00000000
#define     DDRMC_LPDDR4_2133_MR5	        0x00000000
#define     DDRMC_LPDDR4_2133_MR6	        0x00000000
//#define     DDRMC_LPDDR4_2133_MR11	        0x00000065 //ca odt=40, dq odt=48ohm
#define     DDRMC_LPDDR4_2133_MR11	        0x00000014 //ca odt=120ohm, dq odt=40ohm lp4x
//#define     DDRMC_LPDDR4_2133_MR12	        0x0000004D //vref ca = 27%
//#define     DDRMC_LPDDR4_2133_MR12	        0x00000020 //vref ca = 34.1% lp4x
#define     DDRMC_LPDDR4_2133_MR12	        0x00000018 //vref ca = 25.2%
#define     DDRMC_LPDDR4_2133_MR22	        0x00000004 //soc odt=40ohm
#define     D_DDRMC_LPDDR4_TMG0_2133        0x00160019  //t_rp             t_rpab
#define     D_DDRMC_LPDDR4_TMG1_2133        0x050F1E16  //t_rtp    t_mrd   t_wr       t_rcd
#define     D_DDRMC_LPDDR4_TMG2_2133        0x00110809  //t_rtw            t_cke      t_xp
#define     D_DDRMC_LPDDR4_TMG3_2133        0x05040000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs
#define     D_DDRMC_LPDDR4_TMG4_2133        0x15150D04  //t_wtr_cs t_wtr   t_rrd      t_ccd
#define     D_DDRMC_LPDDR4_TMG5_2133        0x00090000  //t_wtr_l          t_rrd_l    t_ccd_l
#define     D_DDRMC_LPDDR4_TMG6_2133        0x0096012B  //t_rfcpb          t_rfc
#define     D_DDRMC_LPDDR4_TMG7_2133        0x00100133  //t_ccdmw          t_xsr
#define     D_DDRMC_LPDDR4_TMG8_2133        0x10100210  //t_cksrx  t_cksre t_ppd      t_escke
#define     D_DDRMC_LPDDR4_TMG9_2133        0x0D602B2F  //t_fc     t_faw              t_ras
#define     D_DDRMC_LPDDR4_TMG10_2133       0x00000000  //t_dllk
#define     D_DDRMC_LPDDR4_TMG11_2133       0x09090909  //dqs_oe   data_oe wdm_lat    wdata_lat
#define     D_DDRMC_LPDDR4_TMG12_2133       0x00001513  //                 data_ie_x8 data_ie_x16
#define     D_DDRMC_LPDDR4_TMG13_2133       0x00000000  //wr/rd dbi
#define     D_DDRMC_LPDDR4_TMG14_2133       0x10000000
#define     D_DDRMC_LPDDR4_TMG15_2133       0x00000000
#define     D_DDRMC_LPDDR4_TMG16_2133       0x00010000
#define     D_DDRMC_LPDDR4_TMG17_2133       0x00000400
#define     D_DDRMC_LPDDR4_TMG18_2133       0x00001000
#define     D_DDRMC_LPDDR4_TMG19_2133       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_2133       0x00000022
//
//
//1866
#define     DDRMC_LPDDR4_1866_MR0		    0x00000000
#define     DDRMC_LPDDR4_1866_MR1		    0x00000064 //nWR=34
#define     DDRMC_LPDDR4_1866_MR2		    0x00000036 //WL=16 RL=32
#define     DDRMC_LPDDR4_1866_MR3	        0x00000030 //PDDS=40 PU-CAL=VDDQ/3
#define     DDRMC_LPDDR4_1866_MR4	        0x00000000
#define     DDRMC_LPDDR4_1866_MR5	        0x00000000
#define     DDRMC_LPDDR4_1866_MR6	        0x00000000
//#define     DDRMC_LPDDR4_1866_MR11	        0x00000045 //ca odt=60, dq odt=48ohm
#define     DDRMC_LPDDR4_1866_MR11	        0x00000014 //ca odt=120, dq odt=40ohm
//#define     DDRMC_LPDDR4_1866_MR12	        0x0000004D //vref ca = 27%
#define     DDRMC_LPDDR4_1866_MR12	        0x00000018 //vref ca = 25.2%
#define     DDRMC_LPDDR4_1866_MR22	        0x00000004 //soc odt=40ohm
#define     D_DDRMC_LPDDR4_TMG0_1866        0x00110014  //t_rp             t_rpab                        
#define     D_DDRMC_LPDDR4_TMG1_1866        0x040a1b11  //t_rtp    t_mrd   t_wr       t_rcd              
#define     D_DDRMC_LPDDR4_TMG2_1866        0x00100708  //t_rtw            t_cke      t_xp
#define     D_DDRMC_LPDDR4_TMG3_1866        0x05040000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs
#define     D_DDRMC_LPDDR4_TMG4_1866        0x13120a04  //t_wtr_cs t_wtr   t_rrd      t_ccd              
#define     D_DDRMC_LPDDR4_TMG5_1866        0x00080000  //t_wtr_l          t_rrd_l    t_ccd_l            
#define     D_DDRMC_LPDDR4_TMG6_1866        0x00830106  //t_rfcpb          t_rfc                         
#define     D_DDRMC_LPDDR4_TMG7_1866        0x0010010d  //t_ccdmw          t_xsr                         
#define     D_DDRMC_LPDDR4_TMG8_1866        0x0e0e020e  //t_cksrx  t_cksre t_ppd      t_escke            
#define     D_DDRMC_LPDDR4_TMG9_1866        0x0bb02628  //t_fc     t_faw              t_ras              
#define     D_DDRMC_LPDDR4_TMG10_1866       0x00000000  //t_dllk                                         
#define     D_DDRMC_LPDDR4_TMG11_1866       0x08080808  //dqs_oe   data_oe wdm_lat    wdata_lat          
#define     D_DDRMC_LPDDR4_TMG12_1866       0x00001311  //                 data_ie_x8 data_ie_x16        
#define     D_DDRMC_LPDDR4_TMG13_1866       0x00000000  //wr dbi
#define     D_DDRMC_LPDDR4_TMG14_1866       0x10000000
#define     D_DDRMC_LPDDR4_TMG15_1866       0x00000000
#define     D_DDRMC_LPDDR4_TMG16_1866       0x00010000
#define     D_DDRMC_LPDDR4_TMG17_1866       0x00000400
#define     D_DDRMC_LPDDR4_TMG18_1866       0x00001000
#define     D_DDRMC_LPDDR4_TMG19_1866       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_1866       0x00000022


//1600
#define     DDRMC_LPDDR4_1600_MR0		    0x00000000
#define     DDRMC_LPDDR4_1600_MR1		    0x00000054 //nWR=30
#define     DDRMC_LPDDR4_1600_MR2		    0x0000002D //WL=14 RL=28
#define     DDRMC_LPDDR4_1600_MR3	        0x00000030 //PDDS=40 PU-CAL=VDDQ/3
#define     DDRMC_LPDDR4_1600_MR4	        0x00000000
#define     DDRMC_LPDDR4_1600_MR5	        0x00000000
#define     DDRMC_LPDDR4_1600_MR6	        0x00000000
//#define     DDRMC_LPDDR4_1600_MR11	        0x00000045 //ca odt=60, dq odt=48ohm
//#define     DDRMC_LPDDR4_1600_MR11	        0x00000002 //ca odt=off, dq odt=80ohm lp4x
#define     DDRMC_LPDDR4_1600_MR11	        0x00000014 //ca odt=120, dq odt=40ohm
//#define     DDRMC_LPDDR4_1600_MR12	        0x0000004D //vref ca = 27%
//#define     DDRMC_LPDDR4_1600_MR12	        0x00000003 //vref ca = 27% lp4
#define     DDRMC_LPDDR4_1600_MR12	        0x00000018 //vref ca = 25.2% lp4
#define     DDRMC_LPDDR4_1600_MR22	        0x00000004 //soc odt=40ohm
#define     D_DDRMC_LPDDR4_TMG0_1600        0x000F0011  //t_rp             t_rpab                        
#define     D_DDRMC_LPDDR4_TMG1_1600        0x0308170F  //t_rtp    t_mrd   t_wr       t_rcd              
#define     D_DDRMC_LPDDR4_TMG2_1600        0x000e0607  //t_rtw            t_cke      t_xp               
#define     D_DDRMC_LPDDR4_TMG3_1600        0x05040000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs
#define     D_DDRMC_LPDDR4_TMG4_1600        0x10100804  //t_wtr_cs t_wtr   t_rrd      t_ccd              
#define     D_DDRMC_LPDDR4_TMG5_1600        0x00070000  //t_wtr_l          t_rrd_l    t_ccd_l            
#define     D_DDRMC_LPDDR4_TMG6_1600        0x007000E0  //t_rfcpb          t_rfc                         
#define     D_DDRMC_LPDDR4_TMG7_1600        0x001000e6  //t_ccdmw          t_xsr                         
#define     D_DDRMC_LPDDR4_TMG8_1600        0x0c0c020c  //t_cksrx  t_cksre t_ppd      t_escke            
#define     D_DDRMC_LPDDR4_TMG9_1600        0x0a002022  //t_fc     t_faw              t_ras              
#define     D_DDRMC_LPDDR4_TMG10_1600       0x00000000  //t_dllk                                         
#define     D_DDRMC_LPDDR4_TMG11_1600       0x07070707  //dqs_oe   data_oe wdm_lat    wdata_lat          
#define     D_DDRMC_LPDDR4_TMG12_1600       0x0000110F  //                 data_ie_x8 data_ie_x16        
#define     D_DDRMC_LPDDR4_TMG13_1600       0x00000000
#define     D_DDRMC_LPDDR4_TMG14_1600       0x10000000
#define     D_DDRMC_LPDDR4_TMG15_1600       0x00000000
#define     D_DDRMC_LPDDR4_TMG16_1600       0x00010000
#define     D_DDRMC_LPDDR4_TMG17_1600       0x00000400
#define     D_DDRMC_LPDDR4_TMG18_1600       0x00001000
#define     D_DDRMC_LPDDR4_TMG19_1600       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_1600       0x00000022


//1333
#define     DDRMC_LPDDR4_1333_MR0		    0x00000000
#define     DDRMC_LPDDR4_1333_MR1		    0x00000044 //nWR=24
#define     DDRMC_LPDDR4_1333_MR2		    0x00000024 //WL=12 RL=24
#define     DDRMC_LPDDR4_1333_MR3	        0x00000032 //PDDS=40 PU-CAL=VDDQ/3
#define     DDRMC_LPDDR4_1333_MR4	        0x00000000
#define     DDRMC_LPDDR4_1333_MR5	        0x00000000
#define     DDRMC_LPDDR4_1333_MR6	        0x00000000
//#define     DDRMC_LPDDR4_1333_MR11	        0x00000045 //ca odt=60, dq odt=48ohm
//#define     DDRMC_LPDDR4_1333_MR11	        0x00000002 //ca odt=off, dq odt=80ohm lp4x
#define     DDRMC_LPDDR4_1333_MR11	        0x00000014 //ca odt=120, dq odt=40ohm
//#define     DDRMC_LPDDR4_1333_MR12	        0x0000004D //vref ca = 27%
//#define     DDRMC_LPDDR4_1333_MR12	        0x00000003 //vref ca = 27% lp4
#define     DDRMC_LPDDR4_1333_MR12	        0x00000018 //vref ca = 25.2% lp4
#define     DDRMC_LPDDR4_1333_MR22	        0x00000004 //soc odt=40ohm
#define     D_DDRMC_LPDDR4_TMG0_1333        0x000c000e  //t_rp             t_rpab                        
#define     D_DDRMC_LPDDR4_TMG1_1333        0x0207140c  //t_rtp    t_mrd   t_wr       t_rcd              
#define     D_DDRMC_LPDDR4_TMG2_1333        0x000c0506  //t_rtw            t_cke      t_xp               
#define     D_DDRMC_LPDDR4_TMG3_1333        0x03020000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
#define     D_DDRMC_LPDDR4_TMG4_1333        0x0e0e0704  //t_wtr_cs t_wtr   t_rrd      t_ccd              
#define     D_DDRMC_LPDDR4_TMG5_1333        0x00060000  //t_wtr_l          t_rrd_l    t_ccd_l            
#define     D_DDRMC_LPDDR4_TMG6_1333        0x005e00bb  //t_rfcpb          t_rfc                         
#define     D_DDRMC_LPDDR4_TMG7_1333        0x001000c0  //t_ccdmw          t_xsr                         
#define     D_DDRMC_LPDDR4_TMG8_1333        0x0a0a020a  //t_cksrx  t_cksre t_ppd      t_escke            
#define     D_DDRMC_LPDDR4_TMG9_1333        0x08601b1c  //t_fc     t_faw              t_ras              
#define     D_DDRMC_LPDDR4_TMG10_1333       0x00000000  //t_dllk                                         
#define     D_DDRMC_LPDDR4_TMG11_1333       0x06060606  //dqs_oe   data_oe wdm_lat    wdata_lat          
#define     D_DDRMC_LPDDR4_TMG12_1333       0x00000e0d  //                 data_ie_x8 data_ie_x16        
#define     D_DDRMC_LPDDR4_TMG13_1333       0x00000000
#define     D_DDRMC_LPDDR4_TMG14_1333       0x10000000
#define     D_DDRMC_LPDDR4_TMG15_1333       0x08400000
#define     D_DDRMC_LPDDR4_TMG16_1333       0x00010000
#define     D_DDRMC_LPDDR4_TMG17_1333       0x00001000
#define     D_DDRMC_LPDDR4_TMG18_1333       0x00010000
#define     D_DDRMC_LPDDR4_TMG19_1333       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_1333       0x00000022


//1200
#define     DDRMC_LPDDR4_1200_MR0		      0x00000840
#define     DDRMC_LPDDR4_1200_MR1		      0x00000001
#define     DDRMC_LPDDR4_1200_MR2		      0x00000018
#define     DDRMC_LPDDR4_1200_MR3	          0x00000000
#define     DDRMC_LPDDR4_1200_MR4	          0x00000000
#define     DDRMC_LPDDR4_1200_MR5	          0x00000400
#define     DDRMC_LPDDR4_1200_MR6	          0x00000800
#define     DDRMC_LPDDR4_1200_MR11	          0x00000000
#define     DDRMC_LPDDR4_1200_MR12	          0x00000000
#define     DDRMC_LPDDR4_1200_MR22	          0x00000000
#define     D_DDRMC_LPDDR4_TMG0_1200        0x00090009  //t_rp             t_rpab                        
#define     D_DDRMC_LPDDR4_TMG1_1200        0x030B1009  //t_rtp    t_mrd   t_wr       t_rcd              
#define     D_DDRMC_LPDDR4_TMG2_1200        0x00060507  //t_rtw            t_cke      t_xp               
#define     D_DDRMC_LPDDR4_TMG3_1200        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
#define     D_DDRMC_LPDDR4_TMG4_1200        0x00090302  //t_wtr_cs t_wtr   t_rrd      t_ccd              
#define     D_DDRMC_LPDDR4_TMG5_1200        0x000E0403  //t_wtr_l          t_rrd_l    t_ccd_l            
#define     D_DDRMC_LPDDR4_TMG6_1200        0x000000D2  //t_rfcpb          t_rfc                         
#define     D_DDRMC_LPDDR4_TMG7_1200        0x000000D8  //t_ccdmw          t_xsr                         
#define     D_DDRMC_LPDDR4_TMG8_1200        0x09090209  //t_cksrx  t_cksre t_ppd      t_escke            
#define     D_DDRMC_LPDDR4_TMG9_1200        0x06001214  //t_fc     t_faw              t_ras              
#define     D_DDRMC_LPDDR4_TMG10_1200       0x00000126  //t_dllk                                         
#define     D_DDRMC_LPDDR4_TMG11_1200       0x05050404  //dqs_oe   data_oe wdm_lat    wdata_lat          
#define     D_DDRMC_LPDDR4_TMG12_1200       0x00000007  //                 data_ie_x8 data_ie_x16        
#define     D_DDRMC_LPDDR4_TMG13_1200       0x00000000
#define     D_DDRMC_LPDDR4_TMG14_1200       0x00000000
#define     D_DDRMC_LPDDR4_TMG15_1200       0x00000000
#define     D_DDRMC_LPDDR4_TMG16_1200       0x07010000
#define     D_DDRMC_LPDDR4_TMG17_1200       0x000fff00
#define     D_DDRMC_LPDDR4_TMG18_1200       0x0003ff00
#define     D_DDRMC_LPDDR4_TMG19_1200       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_1200       0x00000022

//1066
#define     DDRMC_LPDDR4_1066_MR0		      0x00000000
#define     DDRMC_LPDDR4_1066_MR1		      0x00000034
#define     DDRMC_LPDDR4_1066_MR2		      0x0000001b
#define     DDRMC_LPDDR4_1066_MR3	          0x00000032
#define     DDRMC_LPDDR4_1066_MR4	          0x00000000
#define     DDRMC_LPDDR4_1066_MR5	          0x00000000
#define     DDRMC_LPDDR4_1066_MR6	          0x00000000
//#define     DDRMC_LPDDR4_1066_MR11	        0x00000002
#define     DDRMC_LPDDR4_1066_MR11	        0x00000014//0x00000026 //ca odt=120, dq odt=40ohm
//#define     DDRMC_LPDDR4_1066_MR12	        0x00000003
#define     DDRMC_LPDDR4_1066_MR12	        0x00000018 //vref ca = 25.2% lp4
#define     DDRMC_LPDDR4_1066_MR22	      0x00000004
#define     D_DDRMC_LPDDR4_TMG0_1066        0x000a000c  //t_rp             t_rpab                        
#define     D_DDRMC_LPDDR4_TMG1_1066        0x0106110a  //t_rtp    t_mrd   t_wr       t_rcd              
#define     D_DDRMC_LPDDR4_TMG2_1066        0x000a0405  //t_rtw            t_cke      t_xp               
#define     D_DDRMC_LPDDR4_TMG3_1066        0x03020000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
#define     D_DDRMC_LPDDR4_TMG4_1066        0x0c0b0604  //t_wtr_cs t_wtr   t_rrd      t_ccd              
#define     D_DDRMC_LPDDR4_TMG5_1066        0x00050000  //t_wtr_l          t_rrd_l    t_ccd_l            
#define     D_DDRMC_LPDDR4_TMG6_1066        0x004b0096  //t_rfcpb          t_rfc                         
#define     D_DDRMC_LPDDR4_TMG7_1066        0x0010009a  //t_ccdmw          t_xsr                         
#define     D_DDRMC_LPDDR4_TMG8_1066        0x08080208  //t_cksrx  t_cksre t_ppd      t_escke            
#define     D_DDRMC_LPDDR4_TMG9_1066        0x06b01617  //t_fc     t_faw              t_ras              
#define     D_DDRMC_LPDDR4_TMG10_1066       0x00000000  //t_dllk                                         
#define     D_DDRMC_LPDDR4_TMG11_1066       0x05050505  //dqs_oe   data_oe wdm_lat    wdata_lat          
#define     D_DDRMC_LPDDR4_TMG12_1066       0x00000d0b  //                 data_ie_x8 data_ie_x16        
#define     D_DDRMC_LPDDR4_TMG13_1066       0x00000000
#define     D_DDRMC_LPDDR4_TMG14_1066       0x10000000
#define     D_DDRMC_LPDDR4_TMG15_1066       0x08400000
#define     D_DDRMC_LPDDR4_TMG16_1066       0x00010080
#define     D_DDRMC_LPDDR4_TMG17_1066       0x00000400
#define     D_DDRMC_LPDDR4_TMG18_1066       0x00001000
#define     D_DDRMC_LPDDR4_TMG19_1066       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_1066       0x00000022

//933
#define     DDRMC_LPDDR4_933_MR0		      0x00000424
#define     DDRMC_LPDDR4_933_MR1		      0x00000001
#define     DDRMC_LPDDR4_933_MR2		      0x00000008
#define     DDRMC_LPDDR4_933_MR3	          0x00000000
#define     DDRMC_LPDDR4_933_MR4	          0x00000000
#define     DDRMC_LPDDR4_933_MR5	          0x00000400
#define     DDRMC_LPDDR4_933_MR6	          0x00000400
#define     DDRMC_LPDDR4_933_MR11	          0x00000000
#define     DDRMC_LPDDR4_933_MR12	          0x00000000
#define     DDRMC_LPDDR4_933_MR22	          0x00000000
#define     D_DDRMC_LPDDR4_TMG0_933         0x00070007  //t_rp             t_rpab
#define     D_DDRMC_LPDDR4_TMG1_933         0x020B0D07  //t_rtp    t_mrd   t_wr       t_rcd
#define     D_DDRMC_LPDDR4_TMG2_933         0x00040406  //t_rtw            t_cke      t_xp
#define     D_DDRMC_LPDDR4_TMG3_933         0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs
#define     D_DDRMC_LPDDR4_TMG4_933         0x00080202  //t_wtr_cs t_wtr   t_rrd      t_ccd
#define     D_DDRMC_LPDDR4_TMG5_933         0x000B0303  //t_wtr_l          t_rrd_l    t_ccd_l
#define     D_DDRMC_LPDDR4_TMG6_933         0x000000A4  //t_rfcpb          t_rfc
#define     D_DDRMC_LPDDR4_TMG7_933         0x000000A8  //t_ccdmw          t_xsr
#define     D_DDRMC_LPDDR4_TMG8_933         0x07070207  //t_cksrx  t_cksre t_ppd      t_escke
#define     D_DDRMC_LPDDR4_TMG9_933         0x04B00E0F  //t_fc     t_faw              t_ras
#define     D_DDRMC_LPDDR4_TMG10_933        0x00000126  //t_dllk
#define     D_DDRMC_LPDDR4_TMG11_933        0x04040303  //dqs_oe   data_oe wdm_lat    wdata_lat
#define     D_DDRMC_LPDDR4_TMG12_933        0x00000006  //                 data_ie_x8 data_ie_x16
#define     D_DDRMC_LPDDR4_TMG13_933        0x00000000
#define     D_DDRMC_LPDDR4_TMG14_933        0x00000000
#define     D_DDRMC_LPDDR4_TMG15_933        0x00000000
#define     D_DDRMC_LPDDR4_TMG16_933        0x07010000
#define     D_DDRMC_LPDDR4_TMG17_933        0x000fff00
#define     D_DDRMC_LPDDR4_TMG18_933        0x0003ff00
#define     D_DDRMC_LPDDR4_TMG19_933        0x00000000
#define     D_DDRMC_LPDDR4_TMG20_933        0x00000022


//800
#define     DDRMC_LPDDR4_800_MR0		    0x00000000
#define     DDRMC_LPDDR4_800_MR1		    0x00000024 //nWR=16
#define     DDRMC_LPDDR4_800_MR2		    0x00000012 //WL=8 RL=14
#define     DDRMC_LPDDR4_800_MR3	        0x00000033 //PDDS=40 PU-CAL=VDDQ/3
#define     DDRMC_LPDDR4_800_MR4	        0x00000000
#define     DDRMC_LPDDR4_800_MR5	        0x00000000
#define     DDRMC_LPDDR4_800_MR6	        0x00000000
#define     DDRMC_LPDDR4_800_MR11	        0x00000004 //ca odt off; dq odt off
//#define     DDRMC_LPDDR4_800_MR12	        0x00000072 //vref ca = 42%
#define     DDRMC_LPDDR4_800_MR12	        0x00000032 //vref ca = 30%
//#define     DDRMC_LPDDR4_800_MR22	        0x00000006 //soc odt=40ohm
#define     DDRMC_LPDDR4_800_MR22	        0x00000000 //Disabled
#define     D_DDRMC_LPDDR4_TMG0_800         0x00080009  //t_rp             t_rpab
#define     D_DDRMC_LPDDR4_TMG1_800         0x01040d08  //t_rtp    t_mrd   t_wr       t_rcd
#define     D_DDRMC_LPDDR4_TMG2_800         0x00080304  //t_rtw            t_cke      t_xp
#define     D_DDRMC_LPDDR4_TMG3_800         0x03020000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs
#define     D_DDRMC_LPDDR4_TMG4_800         0x09090404  //t_wtr_cs t_wtr   t_rrd      t_ccd
#define     D_DDRMC_LPDDR4_TMG5_800         0x00040000  //t_wtr_l          t_rrd_l    t_ccd_l
#define     D_DDRMC_LPDDR4_TMG6_800         0x00380070  //t_rfcpb          t_rfc
#define     D_DDRMC_LPDDR4_TMG7_800         0x00100073  //t_ccdmw          t_xsr
#define     D_DDRMC_LPDDR4_TMG8_800         0x06060206  //t_cksrx  t_cksre t_ppd      t_escke
#define     D_DDRMC_LPDDR4_TMG9_800         0x05001011  //t_fc     t_faw              t_ras
#define     D_DDRMC_LPDDR4_TMG10_800        0x00000000  //t_dllk
#define     D_DDRMC_LPDDR4_TMG11_800        0x04040404  //dqs_oe   data_oe wdm_lat    wdata_lat
#define     D_DDRMC_LPDDR4_TMG12_800        0x00000908  //                 data_ie_x8 data_ie_x16
#define     D_DDRMC_LPDDR4_TMG13_800        0x00000000
#define     D_DDRMC_LPDDR4_TMG14_800        0x10000000
#define     D_DDRMC_LPDDR4_TMG15_800        0x00000000
#define     D_DDRMC_LPDDR4_TMG16_800        0x00010000
#define     D_DDRMC_LPDDR4_TMG17_800        0x00000400
#define     D_DDRMC_LPDDR4_TMG18_800        0x00001000
#define     D_DDRMC_LPDDR4_TMG19_800        0x00000000
#define     D_DDRMC_LPDDR4_TMG20_800        0x00000022

//400
#define     DDRMC_LPDDR4_400_MR0		      0x00000000
#define     DDRMC_LPDDR4_400_MR1		      0x00000000
#define     DDRMC_LPDDR4_400_MR2		      0x00000000
#define     DDRMC_LPDDR4_400_MR3	          0x00000000
#define     DDRMC_LPDDR4_400_MR4	          0x00000000
#define     DDRMC_LPDDR4_400_MR5	          0x00000000
#define     DDRMC_LPDDR4_400_MR6	          0x00000000
#define     DDRMC_LPDDR4_400_MR22	      0x00000000
#define     D_DDRMC_LPDDR4_TMG0_400        0x000C000C  //t_rp             t_rpab                        
#define     D_DDRMC_LPDDR4_TMG1_400        0x040B150C  //t_rtp    t_mrd   t_wr       t_rcd              
#define     D_DDRMC_LPDDR4_TMG2_400        0x00060608  //t_rtw            t_cke      t_xp               
#define     D_DDRMC_LPDDR4_TMG3_400        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
#define     D_DDRMC_LPDDR4_TMG4_400        0x000B0402  //t_wtr_cs t_wtr   t_rrd      t_ccd              
#define     D_DDRMC_LPDDR4_TMG5_400        0x00110604  //t_wtr_l          t_rrd_l    t_ccd_l            
#define     D_DDRMC_LPDDR4_TMG6_400        0x00000118  //t_rfcpb          t_rfc                         
#define     D_DDRMC_LPDDR4_TMG7_400        0x00000120  //t_ccdmw          t_xsr                         
#define     D_DDRMC_LPDDR4_TMG8_400        0x0C0C020C  //t_cksrx  t_cksre t_ppd      t_escke            
#define     D_DDRMC_LPDDR4_TMG9_400        0x0000181A  //t_fc     t_faw              t_ras              
#define     D_DDRMC_LPDDR4_TMG10_400       0x00000126  //t_dllk                                         
#define     D_DDRMC_LPDDR4_TMG11_400       0x07070606  //dqs_oe   data_oe wdm_lat    wdata_lat          
#define     D_DDRMC_LPDDR4_TMG12_400       0x0000000A  //                 data_ie_x8 data_ie_x16        
#define     D_DDRMC_LPDDR4_TMG13_400       0x00000000
#define     D_DDRMC_LPDDR4_TMG14_400       0x00000000
#define     D_DDRMC_LPDDR4_TMG15_400       0x00000000
#define     D_DDRMC_LPDDR4_TMG16_400       0x07010000
#define     D_DDRMC_LPDDR4_TMG17_400       0x000fff00
#define     D_DDRMC_LPDDR4_TMG18_400       0x0003ff00
#define     D_DDRMC_LPDDR4_TMG19_400       0x00000000
#define     D_DDRMC_LPDDR4_TMG20_400       0x00000022


