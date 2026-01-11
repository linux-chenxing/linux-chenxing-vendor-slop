======================================================
timer_ut.rst is the guide to use sigmastar timer driver through the ut driver.
======================================================
How to get the ut driver:
Use "make" command, it will compile the timer_ut.ko

You just need execute command 'insmod timer_ut.ko' to start timer unit test.
Here is the log in pcupid platform after executing 'insmod timer_ut.ko':

>>>>>>>>>>>>>>TIMER ONESHOT TEST<<<<<<<<<<<<<<<<<<
[TIMER0][UT] set timer for two seconds
[TIMER0][UT] result : SUCCEED
[TIMER1][UT] set timer for two seconds
[TIMER1][UT] result : SUCCEED
[TIMER2][UT] set timer for two seconds
[TIMER2][UT] result : SUCCEED
[TIMER3][UT] set timer for two seconds
[TIMER3][UT] result : SUCCEED
[TIMER4][UT] set timer for two seconds
[TIMER4][UT] result : SUCCEED
[TIMER5][UT] set timer for two seconds
[TIMER5][UT] result : SUCCEED
[TIMER6][UT] set timer for two seconds
[TIMER6][UT] result : SUCCEED
[TIMER7][UT] set timer for two seconds
[TIMER7][UT] result : SUCCEED
[TIMER8][UT] set timer for two seconds
[TIMER8][UT] result : SUCCEED
[TIMER9][UT] set timer for two seconds
[TIMER9][UT] result : SUCCEED
[TIMER10][UT] set timer for two seconds
[TIMER10][UT] result : SUCCEED
[TIMER11][UT] set timer for two seconds
[TIMER11][UT] result : SUCCEED
>>>>>>>>>>>>>>TIMER RUNLOOP TEST<<<<<<<<<<<<<<<<<<
[TIMER0][UT] set timer for two seconds
[TIMER0][UT] result : SUCCEED
[TIMER1][UT] set timer for two seconds
[TIMER1][UT] result : SUCCEED
[TIMER2][UT] set timer for two seconds
[TIMER2][UT] result : SUCCEED
[TIMER3][UT] set timer for two seconds
[TIMER3][UT] result : SUCCEED
[TIMER4][UT] set timer for two seconds
[TIMER4][UT] result : SUCCEED
[TIMER5][UT] set timer for two seconds
[TIMER5][UT] result : SUCCEED
[TIMER6][UT] set timer for two seconds
[TIMER6][UT] result : SUCCEED
[TIMER7][UT] set timer for two seconds
[TIMER7][UT] result : SUCCEED
[TIMER8][UT] set timer for two seconds
[TIMER8][UT] result : SUCCEED
[TIMER9][UT] set timer for two seconds
[TIMER9][UT] result : SUCCEED
[TIMER10][UT] set timer for two seconds
[TIMER10][UT] result : SUCCEED
[TIMER11][UT] set timer for two seconds
[TIMER11][UT] result : SUCCEED
>>>>>>>>>>>>>>TIMER MULTIPLE TEST<<<<<<<<<<<<<<<<<<
[TIMER00+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000003)
[TIMER00+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000005)
[TIMER00+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000009)
[TIMER00+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000011)
[TIMER00+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000021)
[TIMER00+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000041)
[TIMER00+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000081)
[TIMER00+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000101)
[TIMER00+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000201)
[TIMER00+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000401)
[TIMER00+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000801)
[TIMER01+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000003)
[TIMER01+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000006)
[TIMER01+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x0000000a)
[TIMER01+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000012)
[TIMER01+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000022)
[TIMER01+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000042)
[TIMER01+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000082)
[TIMER01+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000102)
[TIMER01+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000202)
[TIMER01+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000402)
[TIMER01+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000802)
[TIMER02+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000005)
[TIMER02+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000006)
[TIMER02+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x0000000c)
[TIMER02+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000014)
[TIMER02+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000024)
[TIMER02+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000044)
[TIMER02+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000084)
[TIMER02+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000104)
[TIMER02+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000204)
[TIMER02+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000404)
[TIMER02+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000804)
[TIMER03+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000009)
[TIMER03+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x0000000a)
[TIMER03+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x0000000c)
[TIMER03+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000018)
[TIMER03+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000028)
[TIMER03+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000048)
[TIMER03+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000088)
[TIMER03+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000108)
[TIMER03+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000208)
[TIMER03+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000408)
[TIMER03+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000808)
[TIMER04+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000011)
[TIMER04+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000012)
[TIMER04+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000014)
[TIMER04+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000018)
[TIMER04+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000030)
[TIMER04+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000050)
[TIMER04+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000090)
[TIMER04+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000110)
[TIMER04+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000210)
[TIMER04+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000410)
[TIMER04+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000810)
[TIMER05+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000021)
[TIMER05+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000022)
[TIMER05+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000024)
[TIMER05+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000028)
[TIMER05+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000030)
[TIMER05+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000060)
[TIMER05+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x000000a0)
[TIMER05+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000120)
[TIMER05+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000220)
[TIMER05+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000420)
[TIMER05+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000820)
[TIMER06+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000041)
[TIMER06+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000042)
[TIMER06+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000044)
[TIMER06+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000048)
[TIMER06+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000050)
[TIMER06+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000060)
[TIMER06+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x000000c0)
[TIMER06+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000140)
[TIMER06+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000240)
[TIMER06+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000440)
[TIMER06+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000840)
[TIMER07+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000081)
[TIMER07+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000082)
[TIMER07+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000084)
[TIMER07+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000088)
[TIMER07+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000090)
[TIMER07+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x000000a0)
[TIMER07+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x000000c0)
[TIMER07+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000180)
[TIMER07+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000280)
[TIMER07+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000480)
[TIMER07+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000880)
[TIMER08+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000101)
[TIMER08+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000102)
[TIMER08+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000104)
[TIMER08+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000108)
[TIMER08+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000110)
[TIMER08+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000120)
[TIMER08+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000140)
[TIMER08+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000180)
[TIMER08+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000300)
[TIMER08+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000500)
[TIMER08+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000900)
[TIMER09+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000201)
[TIMER09+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000202)
[TIMER09+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000204)
[TIMER09+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000208)
[TIMER09+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000210)
[TIMER09+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000220)
[TIMER09+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000240)
[TIMER09+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000280)
[TIMER09+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000300)
[TIMER09+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000600)
[TIMER09+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000a00)
[TIMER10+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000401)
[TIMER10+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000402)
[TIMER10+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000404)
[TIMER10+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000408)
[TIMER10+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000410)
[TIMER10+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000420)
[TIMER10+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000440)
[TIMER10+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000480)
[TIMER10+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000500)
[TIMER10+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000600)
[TIMER10+TIMTER11][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000c00)
[TIMER11+TIMTER00][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000801)
[TIMER11+TIMTER01][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000802)
[TIMER11+TIMTER02][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000804)
[TIMER11+TIMTER03][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000808)
[TIMER11+TIMTER04][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000810)
[TIMER11+TIMTER05][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000820)
[TIMER11+TIMTER06][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000840)
[TIMER11+TIMTER07][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000880)
[TIMER11+TIMTER08][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000900)
[TIMER11+TIMTER09][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000a00)
[TIMER11+TIMTER10][UT] set both two timers for 500 ms
=========================> result : SUCCEED (bitmap: 0x00000c00)
