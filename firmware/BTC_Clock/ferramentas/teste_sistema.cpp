// Telas de sistema no PC: g++ -O2 -I.. teste_sistema.cpp ../tela.cpp -o teste_sistema
#include "../tela.h"
#include <stdio.h>
#include <string.h>

struct SaidaImagem : Saida {
  uint16_t img[240 * 240];
  int x0, y, w;
  void inicio(int x, int yy, int ww, int) override { x0 = x; y = yy; w = ww; }
  void linha(const uint16_t* px, int n) override { memcpy(&img[y * 240 + x0], px, n * 2); y++; }
  void fim() override {}
  void gravar(const char* nome) {
    FILE* f = fopen(nome, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (int i = 0; i < 240 * 240; i++) {
      uint16_t c = img[i];
      unsigned char rgb[3] = {(unsigned char)((c >> 8) & 0xF8), (unsigned char)((c >> 3) & 0xFC), (unsigned char)((c << 3) & 0xF8)};
      fwrite(rgb, 1, 3, f);
    }
    fclose(f);
  }
};


int main() {
  static SaidaImagem s;
  partidaDesenhar(s, "Conectando a TITAN N", "0.4.2"); s.gravar("partida.ppm");
  partidaDesenhar(s, "Conectando a Rede_do_Vizinho_Com_Nome_Muito_Comprido_5G", "0.4.2"); s.gravar("partida_longa.ppm");
  partidaDesenhar(s, "Conectando a minha rede ção", "0.4.2"); s.gravar("partida_acento.ppm");
  EstadoSemWifi e = {"TITAN N", "BTC-Clock", "relogio1234", "192.168.4.1", "0.4.2", 47};
  semWifiDesenhar(s, e, true); s.gravar("semwifi.ppm");
  e.rede = ""; e.proximaS = 0; semWifiDesenhar(s, e, true); s.gravar("semwifi_sem_rede.ppm");
  e.proximaS = 12; semWifiDesenhar(s, e, false); s.gravar("semwifi_contagem.ppm");
  logoDesenhar(s, "Relógio em configuração", "usuário: admin", "senha: relogio1234", "0.4.3"); s.gravar("configurando_novo.ppm");
  logoDesenhar(s, "Relógio em configuração", nullptr, nullptr, "0.4.3"); s.gravar("configurando.ppm");
  // 0.4.6: senha aleatória na tela (rede BTC-Clock, em configuração, senha nova)
  EstadoSemWifi e2 = {"TITAN N", "BTC-Clock", "k7m2-x9pq-4hrt", "192.168.4.1", "0.4.6", 47};
  semWifiDesenhar(s, e2, true); s.gravar("semwifi_046.ppm");
  logoDesenhar(s, "Página: http://192.168.4.1", "usuário admin, senha:", "k7m2-x9pq-4hrt", "0.4.6"); s.gravar("configurando_046.ppm");
  acessoDesenhar(s, "Acesse 192.168.101.21", "Usuário: admin", "k7m2-x9pq-4hrt", "0.6.9"); s.gravar("acesso_069.ppm");
  // 0.7.2: passada com verificação (cores em volta; faixa com o texto visível e apagado) e modo seguro
  for (int i = 0; i < 240 * 240; i++) s.img[i] = 0x07E0;          // verde (uma cor da passada)
  faixaDesenhar(s, 100, 139, "Procurando atualizações"); s.gravar("passada_verif_on.ppm");
  faixaDesenhar(s, 100, 139, nullptr); s.gravar("passada_verif_off.ppm");
  logoDesenhar(s, "Modo seguro", "Acesse 192.168.101.21", "Senha: k7m2-x9pq-4hrt", "0.7.2"); s.gravar("modo_seguro.ppm");
  acessoDesenhar(s, "Acesse: conectando...", "Usuário: admin", "wmwm-mwmw-wmwm", "0.7.1"); s.gravar("acesso_largo.ppm");
  acessoDesenhar(s, "Acesse 192.168.4.1", "Usuário: admin", "Minha.Senha#Escolhida!2026", "0.7.1"); s.gravar("acesso_escolhida.ppm");
  logoDesenhar(s, "Senha nova · 192.168.101.21", "usuário admin, senha:", "k7m2-x9pq-4hrt", "0.4.6"); s.gravar("senha_nova_046.ppm");
  logoDesenhar(s, "Página: http://192.168.4.1", "usuário admin, senha:", "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW", "0.4.6"); s.gravar("senha_32W_046.ppm");
  logoDesenhar(s, "Página: http://192.168.4.1", "usuário admin, senha:", "Abc!defg-1234567-ghIJ#kl", "0.4.6"); s.gravar("senha_24_046.ppm");
  printf("ok\n");
  return 0;
}
