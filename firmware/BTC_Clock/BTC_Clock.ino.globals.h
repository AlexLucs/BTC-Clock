/*@create-file:build.opt@
// Configuração da TFT_eSPI passada como opção de compilação para TODOS os
// arquivos (inclusive os da biblioteca). Assim não é preciso editar o
// User_Setup.h dentro da pasta da biblioteca. Mesmo hardware do
// firmware/User_Setup.h do projeto (ver context.md, seção Hardware).
-DUSER_SETUP_LOADED=1
-DST7789_DRIVER=1
-DTFT_WIDTH=240
-DTFT_HEIGHT=240
-DTFT_RGB_ORDER=1
-DTFT_INVERSION_ON=1
-DTFT_MOSI=13
-DTFT_SCLK=14
-DTFT_CS=15
-DTFT_DC=0
-DTFT_RST=2
-DSPI_FREQUENCY=40000000
-DSPI_READ_FREQUENCY=20000000
-DDISABLE_ALL_LIBRARY_WARNINGS=1
-DUMM_INFO=1
-DUMM_STATS_FULL=1
*/

// TFT_RGB_ORDER=1 é TFT_RGB na TFT_eSPI (TFT_BGR é 0): MADCTL 0x00, como no original.
// As cores ficam certas porque o firmware reaplica a tabela de inicialização do original,
// cujo LCMCTRL (0x2C) liga o XBGR. Só com a inicialização da TFT_eSPI (LCMCTRL 0x0C) o
// painel precisa de MADCTL 0x08: o firmware escreve esse valor quando essa opção é usada.
// UMM_INFO + UMM_STATS_FULL: mínimo real do heap (inclusive durante o handshake
// TLS). Definir qualquer opção UMM_* desliga os padrões do core: UMM_INFO volta à mão.
// Nenhuma fonte da TFT_eSPI: todas as telas usam fontes.h (tela.cpp).

#ifndef SDP_BTC_INO_GLOBALS_H
#define SDP_BTC_INO_GLOBALS_H
#endif
