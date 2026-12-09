/*!
 * URNA ELETRONICA
 * DFRobot UNIHIKER K10
 * Orientacao horizontal - 3
 */

#include "unihiker_k10.h"

UNIHIKER_K10 k10;

const uint8_t screen_dir = 3;

// ==========================================
// 1. TECLADO MATRICIAL
// ==========================================

const ePin_t colunas[4] = { eP3, eP4, eP6, eP8 };
const ePin_t linhas[4] = { eP12, eP13, eP14, eP15 };

const char teclas[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// ==========================================
// 2. CANDIDATOS
// ==========================================

struct Candidato {
  const char* nome;
  const char* numero;
  const char* sigla;
  const char* partido;
};

Candidato reliquias[] = {
  {"Duzzy", "11", "PO", "Partido Origens"},
  {"Facebook Mug", "21", "POG", "Partido Old Gen"},
  {"Teemo's Hat", "38", "PLOL", "Partido League of Legends"},
  {"Emoji do Like", "42", "PAE", "Partido das Almofadas de Emoji"},
  {"Scratch", "56", "PPV", "Partido dos Personagens Virtuais"},
  {"Cuzzy", "67", "PBG", "Partido Bello Gen"}
};

Candidato conjuntos[] = {
  {"EV3", "10", "PO", "Partido Origens"},
  {"MicroBit", "26", "POG", "Partido Old Gen"},
  {"Spike Prime", "69", "PBG", "Partido Bello Gen"},
  {"WeDo", "76", "PCF", "Partido Colonia de Ferias"},
  {"Unihiker K10", "87", "PV", "Partido Visual"},
  {"Arduino", "99", "PQID", "Partido QI Demais"}
};

const int TOTAL_CANDIDATOS = 6;

// ==========================================
// 3. VARIAVEIS DE CONTROLE E CONTAGEM
// ==========================================

// 0 = Inicio
// 1 = Melhor Conjunto
// 2 = Melhor Reliquia
// 3 = Finalizado
// 4 = Painel secreto
// 5 = Confirmacao de voto anulado
// 6 = Resultados - conjuntos
// 7 = Resultados - reliquias
// 8 = Confirmacao de reset

int etapa = 0;

String numeroDigitado = "";
String codigoSecretoDigitado = "";

int indiceSelecionado = -1;
bool votoBranco = false;
int etapaAnteriorAnulacao = 0;

Candidato votoConjunto;
Candidato votoReliquia;

// Contagem dos votos por candidato
int votosConjunto[TOTAL_CANDIDATOS] = {0};
int votosReliquia[TOTAL_CANDIDATOS] = {0};

// Contagem de votos brancos e anulados por categoria
int brancosConjunto = 0;
int brancosReliquia = 0;
int anuladosConjunto = 0;
int anuladosReliquia = 0;

// ==========================================
// 4. FUNCOES AUXILIARES
// ==========================================

void limparTela() {
  k10.canvas->canvasClear();
}

void atualizarTela() {
  k10.canvas->updateCanvas();
}

const char* nomeEtapa() {
  if (etapa == 1) return "MELHOR CONJUNTO";
  if (etapa == 2) return "MELHOR RELIQUIA";
  return "";
}

void limparVotoAtual() {
  numeroDigitado = "";
  indiceSelecionado = -1;
  votoBranco = false;
}

void zerarVotos() {
  for (int i = 0; i < TOTAL_CANDIDATOS; i++) {
    votosConjunto[i] = 0;
    votosReliquia[i] = 0;
  }

  brancosConjunto = 0;
  brancosReliquia = 0;
  anuladosConjunto = 0;
  anuladosReliquia = 0;
}

// ==========================================
// 5. LEITURA DO TECLADO
// ==========================================

char lerTeclado() {
  for (int c = 0; c < 4; c++) {
    for (int i = 0; i < 4; i++) {
      digital_write(colunas[i], HIGH);
    }

    digital_write(colunas[c], LOW);
    delayMicroseconds(100);

    for (int l = 0; l < 4; l++) {
      if (digital_read(linhas[l]) == LOW) {
        delay(35);

        if (digital_read(linhas[l]) == LOW) {
          char tecla = teclas[l][c];

          while (digital_read(linhas[l]) == LOW) {
            delay(5);
          }

          delay(35);
          return tecla;
        }
      }
    }
  }

  return '\0';
}

// ==========================================
// 6. LOCALIZAR CANDIDATO
// ==========================================

int buscarCandidato(String numero, Candidato lista[], int quantidade) {
  for (int i = 0; i < quantidade; i++) {
    if (numero == lista[i].numero) {
      return i;
    }
  }
  return -1;
}

void localizarCandidato() {
  indiceSelecionado = -1;

  if (numeroDigitado.length() != 2) {
    return;
  }

  if (etapa == 1) {
    indiceSelecionado = buscarCandidato(numeroDigitado, conjuntos, TOTAL_CANDIDATOS);
  }
  else if (etapa == 2) {
    indiceSelecionado = buscarCandidato(numeroDigitado, reliquias, TOTAL_CANDIDATOS);
  }
}

// ==========================================
// 7. TELA INICIAL
// ==========================================

void desenharTelaInicial() {
  limparTela();

  k10.canvas->canvasText(
    "URNA ELETRONICA",
    15, 20, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "APERTE CONFIRMAR",
    15, 80, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "PARA INICIAR A VOTACAO",
    15, 120, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "D = CONFIRMAR",
    15, 165, 0x0000AA,
    Canvas::eCNAndENFont16, 40, true
  );

  // Mostra o codigo secreto conforme ele e digitado.
  if (codigoSecretoDigitado.length() > 0) {
    k10.canvas->canvasText(
      String("CODIGO: ") + codigoSecretoDigitado,
      15, 215, 0xAA0000,
      Canvas::eCNAndENFont16, 40, true
    );
  }

  atualizarTela();
}

void telaInicial() {
  etapa = 0;
  codigoSecretoDigitado = "";
  desenharTelaInicial();
}

// ==========================================
// 8. TELA DE VOTACAO
// ==========================================

void telaVotacao() {
  limparTela();

  k10.canvas->canvasText(
    "CONJUNTO > RELIQUIA",
    10, 5, 0x555555,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    nomeEtapa(),
    10, 35, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "DIGITE O NUMERO DO CANDIDATO",
    10, 85, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
  atualizarSelecao();
}

// ==========================================
// 9. MOSTRAR CANDIDATO
// ==========================================

void mostrarCandidato(Candidato candidato) {
  limparTela();

  k10.canvas->canvasText(
    nomeEtapa(),
    10, 5, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "[ FOTO ]",
    220, 75, 0x555555,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    candidato.nome,
    10, 75, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    String("Numero: ") + candidato.numero,
    10, 115, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    String("Partido: ") + candidato.sigla,
    10, 145, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    candidato.partido,
    10, 175, 0x555555,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "D = CONFIRMAR   B = CORRIGIR",
    10, 220, 0x0000AA,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

// ==========================================
// 10. ATUALIZAR SELECAO
// ==========================================

void atualizarSelecao() {
  limparTela();

  k10.canvas->canvasText(
    nomeEtapa(),
    10, 10, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "NUMERO:",
    10, 65, 0x555555,
    Canvas::eCNAndENFont16, 40, true
  );

  String exibicao = numeroDigitado;
  while (exibicao.length() < 2) {
    exibicao += "_";
  }

  k10.canvas->canvasText(
    exibicao,
    10, 100, 0x0000AA,
    Canvas::eCNAndENFont24, 40, true
  );

  if (votoBranco) {
    k10.canvas->canvasText(
      "VOTO EM BRANCO",
      10, 150, 0x0000AA,
      Canvas::eCNAndENFont24, 40, true
    );
  }
  else if (indiceSelecionado >= 0) {
    Candidato candidato;

    if (etapa == 1) candidato = conjuntos[indiceSelecionado];
    else candidato = reliquias[indiceSelecionado];

    k10.canvas->canvasText(
      candidato.nome,
      10, 155, 0x008000,
      Canvas::eCNAndENFont24, 40, true
    );

    k10.canvas->canvasText(
      candidato.sigla,
      10, 185, 0x555555,
      Canvas::eCNAndENFont16, 40, true
    );
  }
  else if (numeroDigitado.length() == 2) {
    k10.canvas->canvasText(
      "NUMERO INVALIDO",
      10, 150, 0xFF0000,
      Canvas::eCNAndENFont16, 40, true
    );

    k10.canvas->canvasText(
      "D = CONFIRMAR ANULACAO",
      10, 180, 0xFF0000,
      Canvas::eCNAndENFont16, 40, true
    );
  }

  k10.canvas->canvasText(
    "D: CONFIRMAR  B: CORRIGIR",
    10, 220, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "C: BRANCO",
    10, 245, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

// ==========================================
// 11. TELA DE VOTO ANULADO
// ==========================================

void telaConfirmarAnulacao() {
  etapaAnteriorAnulacao = etapa;
  etapa = 5;
  limparTela();

  k10.canvas->canvasText(
    "NUMERO INVALIDO",
    10, 45, 0xFF0000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "O VOTO SERA ANULADO",
    10, 100, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "D = CONFIRMAR",
    10, 165, 0x0000AA,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "B = VOLTAR E CORRIGIR",
    10, 200, 0x0000AA,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

// ==========================================
// 12. FLUXO DE VOTACAO
// ==========================================

void iniciarSegundaCategoria() {
  limparVotoAtual();
  telaVotacao();
}

void finalizarVotacao() {
  limparTela();

  k10.canvas->canvasText(
    "VOTACAO FINALIZADA",
    10, 55, 0x008000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "VOTO REGISTRADO",
    10, 115, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();

  delay(1800);
  limparVotoAtual();
  telaInicial();
}

void registrarVotoBranco() {
  if (etapa == 1) {
    brancosConjunto++;
    etapa = 2;
    iniciarSegundaCategoria();
  }
  else if (etapa == 2) {
    brancosReliquia++;
    finalizarVotacao();
  }
}

void registrarVotoAnulado() {
  // A tela de confirmacao muda etapa para 5.
  // Por isso, usamos a etapa salva antes de abrir essa tela.
  if (etapaAnteriorAnulacao == 1) {
    anuladosConjunto++;
    etapa = 2;
    iniciarSegundaCategoria();
  }
  else if (etapaAnteriorAnulacao == 2) {
    anuladosReliquia++;
    finalizarVotacao();
  }
}

void confirmarVoto() {
  if (votoBranco) {
    registrarVotoBranco();
    return;
  }

  if (indiceSelecionado < 0) {
    if (numeroDigitado.length() == 2) {
      telaConfirmarAnulacao();
    }
    else {
      mensagemErro();
    }
    return;
  }

  if (etapa == 1) {
    votosConjunto[indiceSelecionado]++;
    votoConjunto = conjuntos[indiceSelecionado];

    etapa = 2;
    iniciarSegundaCategoria();
  }
  else if (etapa == 2) {
    votosReliquia[indiceSelecionado]++;
    votoReliquia = reliquias[indiceSelecionado];

    finalizarVotacao();
  }
}

// ==========================================
// 13. MENSAGEM DE ERRO
// ==========================================

void mensagemErro() {
  limparTela();

  k10.canvas->canvasText(
    "DIGITE UM NUMERO",
    10, 80, 0xFF0000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "DE DOIS DIGITOS",
    10, 125, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
  delay(1000);
  atualizarSelecao();
}

// ==========================================
// 14. PAINEL SECRETO
// ==========================================

void telaPainelSecreto() {
  etapa = 4;
  limparTela();

  k10.canvas->canvasText(
    "PAINEL ADMINISTRATIVO",
    10, 15, 0xAA0000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "1 = VOTOS CONJUNTO",
    10, 75, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "2 = VOTOS RELIQUIA",
    10, 110, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "3 = RESETAR TODOS OS VOTOS",
    10, 145, 0xFF0000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "4 = GERAR QR ZERESIMA",
    10, 180, 0x008000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "B = VOLTAR AO INICIO",
    10, 220, 0x0000AA,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

void telaResultadosConjunto() {
  etapa = 6;
  limparTela();

  k10.canvas->canvasText(
    "VOTOS - CONJUNTOS",
    10, 5, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  for (int i = 0; i < TOTAL_CANDIDATOS; i++) {
    int y = 40 + (i * 30);
    String linha = String(conjuntos[i].numero) + " " +
                   conjuntos[i].nome + ": " + String(votosConjunto[i]);

    k10.canvas->canvasText(
      linha.c_str(),
      10, y, 0x000000,
      Canvas::eCNAndENFont16, 40, true
    );
  }

  k10.canvas->canvasText(
    String("Brancos: ") + brancosConjunto + "  Anulados: " + anuladosConjunto,
    10, 225, 0x555555,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

void telaResultadosReliquia() {
  etapa = 7;
  limparTela();

  k10.canvas->canvasText(
    "VOTOS - RELIQUIAS",
    10, 5, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  for (int i = 0; i < TOTAL_CANDIDATOS; i++) {
    int y = 40 + (i * 30);
    String linha = String(reliquias[i].numero) + " " +
                   reliquias[i].nome + ": " + String(votosReliquia[i]);

    k10.canvas->canvasText(
      linha.c_str(),
      10, y, 0x000000,
      Canvas::eCNAndENFont16, 40, true
    );
  }

  k10.canvas->canvasText(
    String("Brancos: ") + brancosReliquia + "  Anulados: " + anuladosReliquia,
    10, 225, 0x555555,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

String gerarRelatorioZeresima() {
  String relatorio = "ZERESIMA - URNA ELETRONICA\\n";
  relatorio += "RESULTADO DA VOTACAO\\n\\n";
  relatorio += "CATEGORIA: CONJUNTOS\\n";

  int totalConjuntos = brancosConjunto + anuladosConjunto;
  for (int i = 0; i < TOTAL_CANDIDATOS; i++) {
    relatorio += String(conjuntos[i].numero) + " - " +
                 conjuntos[i].nome + " (" + conjuntos[i].sigla + "): " +
                 String(votosConjunto[i]) + "\\n";
    totalConjuntos += votosConjunto[i];
  }

  relatorio += "Brancos: " + String(brancosConjunto) + "\\n";
  relatorio += "Anulados: " + String(anuladosConjunto) + "\\n";
  relatorio += "Total conjuntos: " + String(totalConjuntos) + "\\n\\n";
  relatorio += "CATEGORIA: RELIQUIAS\\n";

  int totalReliquias = brancosReliquia + anuladosReliquia;
  for (int i = 0; i < TOTAL_CANDIDATOS; i++) {
    relatorio += String(reliquias[i].numero) + " - " +
                 reliquias[i].nome + " (" + reliquias[i].sigla + "): " +
                 String(votosReliquia[i]) + "\\n";
    totalReliquias += votosReliquia[i];
  }

  relatorio += "Brancos: " + String(brancosReliquia) + "\\n";
  relatorio += "Anulados: " + String(anuladosReliquia) + "\\n";
  relatorio += "Total reliquias: " + String(totalReliquias) + "\\n";
  return relatorio;
}

void telaQRCodeZeresima() {
  etapa = 9;
  limparTela();

  k10.canvas->canvasText(
    "ZERESIMA - QR CODE",
    10, 5, 0x000000,
    Canvas::eCNAndENFont24, 40, true
  );

  // O QR contem os dados em texto para leitura por um celular.
  k10.canvasDrawCode(gerarRelatorioZeresima());
  atualizarTela();
}

void telaConfirmarReset() {
  etapa = 8;
  limparTela();

  k10.canvas->canvasText(
    "RESETAR CONTAGEM?",
    10, 55, 0xFF0000,
    Canvas::eCNAndENFont24, 40, true
  );

  k10.canvas->canvasText(
    "TODOS OS VOTOS SERAO",
    10, 105, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "APAGADOS DEFINITIVAMENTE",
    10, 135, 0x000000,
    Canvas::eCNAndENFont16, 40, true
  );

  k10.canvas->canvasText(
    "D = SIM   B = NAO",
    10, 195, 0x0000AA,
    Canvas::eCNAndENFont16, 40, true
  );

  atualizarTela();
}

// ==========================================
// 15. PROCESSAMENTO DAS TECLAS
// ==========================================

void processarTecla(char tecla) {
  // TELA INICIAL: codigo secreto ou inicio da votacao
  if (etapa == 0) {
    if (tecla == 'D') {
      codigoSecretoDigitado = "";
      etapa = 1;
      limparVotoAtual();
      telaVotacao();
      return;
    }

    // O codigo secreto e digitado na tela inicial.
    // A tecla A inicia a sequencia; os demais caracteres sao numericos.
    if (tecla == 'A') {
      codigoSecretoDigitado = "A";
      desenharTelaInicial();
      return;
    }

    if (codigoSecretoDigitado.length() > 0 && tecla >= '0' && tecla <= '9') {
      codigoSecretoDigitado += tecla;
      desenharTelaInicial();

      if (codigoSecretoDigitado == "A7355608") {
        codigoSecretoDigitado = "";
        telaPainelSecreto();
        return;
      }

      if (codigoSecretoDigitado.length() >= 8) {
        codigoSecretoDigitado = "";
        desenharTelaInicial();
      }
      return;
    }

    // Qualquer outra tecla cancela a digitacao do codigo.
    if (tecla != '\0') {
      codigoSecretoDigitado = "";
    }
    return;
  }

  // PAINEL ADMINISTRATIVO
  if (etapa == 4) {
    if (tecla == '1') {
      telaResultadosConjunto();
    }
    else if (tecla == '2') {
      telaResultadosReliquia();
    }
    else if (tecla == '3') {
      telaConfirmarReset();
    }
    else if (tecla == '4') {
      telaQRCodeZeresima();
    }
    else if (tecla == 'B') {
      telaInicial();
    }
    return;
  }

  // RESULTADOS DE CONJUNTOS
  if (etapa == 6) {
    if (tecla == 'B' || tecla == 'D') {
      telaPainelSecreto();
    }
    return;
  }

  // RESULTADOS DE RELIQUIAS
  if (etapa == 7) {
    if (tecla == 'B' || tecla == 'D') {
      telaPainelSecreto();
    }
    return;
  }

  // QR CODE DA ZERESIMA
  if (etapa == 9) {
    if (tecla == 'B' || tecla == 'D') {
      k10.clearCode();
      telaPainelSecreto();
    }
    return;
  }

  // CONFIRMACAO DO RESET
  if (etapa == 8) {
    if (tecla == 'D') {
      zerarVotos();
      telaPainelSecreto();
    }
    else if (tecla == 'B') {
      telaPainelSecreto();
    }
    return;
  }

  // CONFIRMACAO DE VOTO ANULADO
  if (etapa == 5) {
    if (tecla == 'D') {
      registrarVotoAnulado();
    }
    else if (tecla == 'B') {
      etapa = etapaAnteriorAnulacao;
      localizarCandidato();
      atualizarSelecao();
    }
    return;
  }

  // DIGITAR NUMEROS
  if (tecla >= '0' && tecla <= '9') {
    if (votoBranco) {
      votoBranco = false;
    }

    if (numeroDigitado.length() < 2) {
      numeroDigitado += tecla;
      localizarCandidato();
      atualizarSelecao();
    }
    return;
  }

  // B = CORRIGIR
  if (tecla == 'B') {
    if (votoBranco) {
      votoBranco = false;
    }
    else if (numeroDigitado.length() > 0) {
      numeroDigitado.remove(numeroDigitado.length() - 1);
    }

    localizarCandidato();
    atualizarSelecao();
    return;
  }

  // C = BRANCO
  if (tecla == 'C') {
    numeroDigitado = "";
    indiceSelecionado = -1;
    votoBranco = true;
    atualizarSelecao();
    return;
  }

  // D = CONFIRMAR
  if (tecla == 'D') {
    confirmarVoto();
    return;
  }
}

// ==========================================
// 16. SETUP
// ==========================================

void setup() {
  k10.begin();
  Serial.begin(9600);

  k10.initScreen(screen_dir);
  k10.creatCanvas();

  for (int i = 0; i < 4; i++) {
    digital_write(colunas[i], HIGH);
  }

  telaInicial();
  Serial.println("URNA INICIADA");
}

// ==========================================
// 17. LOOP
// ==========================================

void loop() {
  char tecla = lerTeclado();

  if (tecla != '\0') {
    Serial.print("Tecla: ");
    Serial.println(tecla);

    processarTecla(tecla);
  }
}
