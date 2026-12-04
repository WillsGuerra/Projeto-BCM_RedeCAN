#include <assert.h>
#include <stdio.h>
#include "pcm_decode.h"
int main(void) {
 uint8_t data[8]={0xB8,0x0B,0,50,120,0,1,0}, v=0;
 for(unsigned i=0;i<256;i++) {
   data[2]=(uint8_t)i; data[0]=(uint8_t)(255-i);
   assert(bcm_pcm_decode(0x100,0,0,8,data,2,&v)&&v==i);
   assert(bcm_pcm_decode(0x100,0,0,8,data,0,&v)&&v==255-i);
 }
 assert(!bcm_pcm_decode(0x200,0,0,8,data,2,&v));
 assert(!bcm_pcm_decode(0x100,1,0,8,data,2,&v));
 assert(!bcm_pcm_decode(0x100,0,1,8,data,2,&v));
 for(unsigned i=0;i<8;i++) assert(!bcm_pcm_decode(0x100,0,0,i,data,2,&v));
 assert(!bcm_pcm_decode(0x100,0,0,8,data,1,&v));
 puts("PCM: 512 decodificacoes e rejeicao de frames invalidos OK");
}
