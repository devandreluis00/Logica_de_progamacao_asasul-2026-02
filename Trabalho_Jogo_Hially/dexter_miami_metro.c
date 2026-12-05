/* ===================== 1. BIBLIOTECAS ===================== */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

/* ===================== 2. CONSTANTES ===================== */
#define NUM_SUSPEITOS 4     /* suspeitos por caso */
#define NUM_EVIDENCIAS 4    /* evidencias por caso (uma por local) */
#define NUM_CASOS 2         /* casos disponiveis */
#define NUM_VERSOES 3       /* versoes de cada evidencia (variam a cada partida) */
#define TENTATIVAS_INICIAIS 4

/* ===================== 3. STRUCTS ===================== */
typedef struct {
    char nome[30];
    char profissao[30];
    char departamento[30];
    int nivelAcesso;
    char turno[15];
} Suspeito;

typedef struct {
    char titulo[40];
    char descricao[180];
    char locais[4][30];     /* quatro locais de investigacao */
} Caso;

typedef struct {
    char nome[30];
    char descricao[160];
    int descoberta;         /* 0 = nao encontrada, 1 = encontrada */
} Evidencia;

/* ===================== 4. PROTOTIPOS ===================== */
int lerOpcao(int minimo, int maximo);
void carregarCasos(Caso casos[]);
void definirSuspeito(Suspeito *s, const char *nome, const char *profissao,
                     const char *departamento, int acesso, const char *turno);
void carregarSuspeitos(Suspeito suspeitos[], int indiceCaso);
int sortearCulpado(int usados[]);
void montarEvidencias(Evidencia evidencias[], int indiceCaso, Suspeito culpado);
void sortearVitima(char vitima[], int indiceCaso);
void prepararPartida(int mapa[2][2], int *tentativas, int *indiceCulpado,
                     Evidencia evidencias[], Suspeito suspeitos[], int indiceCaso,
                     int usados[], char vitima[]);
int escolherCaso(Caso casos[]);
int contarEvidencias(Evidencia evidencias[]);
void listarSuspeitos(Suspeito suspeitos[]);
void mostrarMapa(int mapa[2][2], Caso caso);
void investigarLocal(int mapa[2][2], Caso caso, Evidencia evidencias[], int *tentativas);
void analisarEvidencias(Evidencia evidencias[]);
void relatorioForense(Evidencia evidencias[], Caso caso, int tentativas, char vitima[]);
void revelarCulpado(int indiceCaso, int indiceCulpado, Suspeito suspeitos[]);
int acusar(Suspeito suspeitos[], int indiceCaso, int indiceCulpado);
void mostrarMenu(int tentativas, Caso caso);

/* ===================== 5. FUNCOES AUXILIARES ===================== */

/* Le um inteiro entre minimo e maximo. Repete ate a entrada ser valida
 * (rejeita letras, numeros fora do intervalo e lixo apos o numero).
 * Os limites sao recebidos por valor. */
int lerOpcao(int minimo, int maximo) {
    char linha[64];
    int numero;
    char resto;

    while (1) {
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            exit(0);    /* fim da entrada (Ctrl+D / Ctrl+Z) */
        }
        /* sscanf devolve 1 se leu so um inteiro; o %c detecta sobras */
        if (sscanf(linha, "%d %c", &numero, &resto) == 1 &&
            numero >= minimo && numero <= maximo) {
            return numero;
        }
        printf("Opcao invalida. Digite um numero de %d a %d: ", minimo, maximo);
    }
}

/* Preenche o vetor com os dois casos disponiveis. */
void carregarCasos(Caso casos[]) {
    Caso lista[NUM_CASOS] = {
        {"O Assassino do Caminhao de Gelo",
         "Corpos sem uma gota de sangue aparecem posados pela cidade e um caminhao frigorifico e visto fugindo. O assassino provoca a equipe do Miami Metro.",
         {"Pista de Patinacao", "Camara Fria", "Apartamento do Dexter", "Estacionamento"}},
        {"O Acougueiro de Bay Harbor",
         "Mergulhadores acharam cerca de trinta sacos com restos humanos no fundo da baia. O FBI chegou para cacar o Acougueiro de Bay Harbor.",
         {"Fundo da Baia", "Marina", "Carro do Doakes", "Cabana nos Pantanos"}}
    };
    int i;
    for (i = 0; i < NUM_CASOS; i++) {
        casos[i] = lista[i];
    }
}

/* Preenche UM suspeito. 's' e recebido por ENDERECO (ponteiro), por isso
 * a funcao altera o suspeito original do vetor. */
void definirSuspeito(Suspeito *s, const char *nome, const char *profissao,
                     const char *departamento, int acesso, const char *turno) {
    strcpy(s->nome, nome);
    strcpy(s->profissao, profissao);
    strcpy(s->departamento, departamento);
    s->nivelAcesso = acesso;
    strcpy(s->turno, turno);
}

/* Preenche o vetor com os 4 suspeitos do caso.
 *
 * PLANEJAMENTO DOS ATRIBUTOS (garante a regra das evidencias):
 *  - Os suspeitos formam DOIS PARES. Em cada par, departamento, nivel de
 *    acesso e profissao sao IGUAIS. Assim, as 3 primeiras evidencias
 *    nunca separam os dois suspeitos de um mesmo par.
 *  - O TURNO e o que desempata: em cada par, um e Diurno e o outro Noturno.
 *    So a 4a evidencia (o turno) revela o culpado. */
void carregarSuspeitos(Suspeito suspeitos[], int indiceCaso) {
    if (indiceCaso == 0) {          /* Caso 1: Caminhao de Gelo */
        definirSuspeito(&suspeitos[0], "Brian Moser (Rudy Cooper)", "Profissional de saude",
                        "Clinicas e Consultorios", 3, "Noturno");
        definirSuspeito(&suspeitos[1], "Dr. Emmett Meridian", "Profissional de saude",
                        "Clinicas e Consultorios", 3, "Diurno");
        definirSuspeito(&suspeitos[2], "Tony Tucci", "Atendimento ao publico",
                        "Lazer e Hotelaria", 1, "Noturno");
        definirSuspeito(&suspeitos[3], "Rita Bennett", "Atendimento ao publico",
                        "Lazer e Hotelaria", 1, "Diurno");
    } else {                        /* Caso 2: Acougueiro de Bay Harbor */
        definirSuspeito(&suspeitos[0], "James Doakes", "Policial",
                        "Homicidios", 4, "Diurno");
        definirSuspeito(&suspeitos[1], "Maria LaGuerta", "Policial",
                        "Homicidios", 4, "Noturno");
        definirSuspeito(&suspeitos[2], "Dexter Morgan", "Colaborador civil",
                        "Apoio Civil", 2, "Diurno");
        definirSuspeito(&suspeitos[3], "Lila Tournay", "Colaborador civil",
                        "Apoio Civil", 2, "Noturno");
    }
}

/* Sorteia um culpado que ainda NAO foi usado neste caso.
 * 'usados' e o vetor do caso (1 = ja foi culpado em outra partida).
 * Quando os 4 suspeitos ja foram culpados, o vetor e zerado e o ciclo recomeca. */
int sortearCulpado(int usados[]) {
    int i, livres = 0, alvo, contador = 0;

    for (i = 0; i < NUM_SUSPEITOS; i++) {
        if (usados[i] == 0) livres++;
    }
    if (livres == 0) {                  /* todos ja foram: recomeca */
        for (i = 0; i < NUM_SUSPEITOS; i++) usados[i] = 0;
        livres = NUM_SUSPEITOS;
    }

    alvo = rand() % livres;             /* escolhe entre os que sobraram */
    for (i = 0; i < NUM_SUSPEITOS; i++) {
        if (usados[i] == 0) {
            if (contador == alvo) {
                usados[i] = 1;          /* marca como ja usado */
                return i;
            }
            contador++;
        }
    }
    return 0;
}

/* Monta as 4 evidencias do caso a partir do culpado.
 * 'culpado' e recebido por VALOR (copia): a funcao so le os dados.
 *
 * A evidencia numero 1 revela o departamento, a 2 o nivel de acesso,
 * a 3 a profissao e a 4 o turno do culpado. Cada uma tem NUM_VERSOES
 * textos diferentes; um e sorteado a cada partida. */
void montarEvidencias(Evidencia evidencias[], int indiceCaso, Suspeito culpado) {
    /* Indices: [caso][numero da evidencia][versao]. O %s recebe o dado do culpado. */
    const char *nomes[NUM_CASOS][NUM_EVIDENCIAS][NUM_VERSOES] = {
        {   /* Caso 1: Caminhao de Gelo */
            {"Cracha congelado", "Etiqueta no gelo", "Fio de cabelo"},
            {"Chave copiada", "Boneca mutilada", "Recado na geladeira"},
            {"Perna protetica", "Marca de sapato", "Gravacao de camera"},
            {"Registro da camara fria", "Cadeado cortado", "Gelo derretido"}
        },
        {   /* Caso 2: Acougueiro de Bay Harbor */
            {"Saco de restos humanos", "Fio de cabelo no saco", "Corda de mergulho"},
            {"Caixa de laminas de sangue", "Chave do patio da policia", "Carro de criminoso no patio"},
            {"Registro falsificado", "Marca de ferramenta", "Bilhete do FBI"},
            {"Filmagem do barco", "Registro da marina", "Testemunha do cais"}
        }
    };
    const char *modelos[NUM_CASOS][NUM_EVIDENCIAS][NUM_VERSOES] = {
        {
            {"O cracha congelado pertence ao departamento: %s.",
             "A etiqueta colada no gelo veio do departamento: %s.",
             "O fio de cabelo e de alguem do departamento: %s."},
            {"A chave copiada abre portas de nivel de acesso %s.",
             "A boneca foi deixada por quem tem acesso de nivel %s.",
             "O recado foi deixado por quem tem credencial de nivel %s."},
            {"A perna protetica foi manuseada por alguem da profissao: %s.",
             "A marca de sapato e tipica de quem trabalha como: %s.",
             "A gravacao mostra alguem cuja profissao e: %s."},
            {"A camara fria foi aberta durante o turno: %s.",
             "O cadeado foi cortado durante o turno: %s.",
             "O gelo derretido mostra que o corpo foi deixado no turno: %s."}
        },
        {
            {"O saco foi lacrado com material do departamento: %s.",
             "O fio de cabelo no saco e de alguem do departamento: %s.",
             "A corda tem marca do almoxarifado do departamento: %s."},
            {"A caixa estava escondida por alguem com nivel de acesso %s.",
             "A chave do patio da policia so abre para quem tem nivel de acesso %s.",
             "O carro do criminoso estava no patio, so acessivel a quem tem nivel de acesso %s."},
            {"Os registros foram falsificados por alguem da profissao: %s.",
             "Os cortes mostram a pratica de alguem da profissao: %s.",
             "O bilhete usa o jargao de alguem da profissao: %s."},
            {"O barco foi filmado na marina durante o turno: %s.",
             "O livro da marina registra o barco saindo no turno: %s.",
             "Um pescador viu alguem mexendo no barco durante o turno: %s."}
        }
    };
    char valores[NUM_EVIDENCIAS][30];
    int i, versao;

    strcpy(valores[0], culpado.departamento);
    sprintf(valores[1], "%d", culpado.nivelAcesso);
    strcpy(valores[2], culpado.profissao);
    strcpy(valores[3], culpado.turno);

    for (i = 0; i < NUM_EVIDENCIAS; i++) {
        versao = rand() % NUM_VERSOES;          /* sorteia a versao do texto */
        strcpy(evidencias[i].nome, nomes[indiceCaso][i][versao]);
        sprintf(evidencias[i].descricao, modelos[indiceCaso][i][versao], valores[i]);
        evidencias[i].descoberta = 0;           /* ninguem encontrou ainda */
    }
}

/* Sorteia a vitima do caso e copia o texto para 'vitima'. */
void sortearVitima(char vitima[], int indiceCaso) {
    const char *vitimas[NUM_CASOS][NUM_VERSOES] = {
        {"uma mulher sem identificacao, encontrada sem uma gota de sangue",
         "uma jovem desaparecida ha tres dias",
         "um funcionario da pista de patinacao"},
        {"um traficante que a justica deixou escapar",
         "um suspeito absolvido por falta de provas",
         "um homem solto por erro de um tribunal"}
    };
    strcpy(vitima, vitimas[indiceCaso][rand() % NUM_VERSOES]);
}

/* Zera uma partida: limpa o mapa, devolve as tentativas, sorteia o culpado,
 * gera as evidencias e a vitima. Recebe ENDERECOS para alterar as
 * variaveis da main. */
void prepararPartida(int mapa[2][2], int *tentativas, int *indiceCulpado,
                     Evidencia evidencias[], Suspeito suspeitos[], int indiceCaso,
                     int usados[], char vitima[]) {
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            mapa[i][j] = 0;
        }
    }
    *tentativas = TENTATIVAS_INICIAIS;
    carregarSuspeitos(suspeitos, indiceCaso);
    *indiceCulpado = sortearCulpado(usados);
    montarEvidencias(evidencias, indiceCaso, suspeitos[*indiceCulpado]);
    sortearVitima(vitima, indiceCaso);
}

/* Mostra os casos e devolve o indice do escolhido (0 a NUM_CASOS-1),
 * ou -1 se o jogador quiser sair do programa. */
int escolherCaso(Caso casos[]) {
    int i, opcao;

    printf("\n===== ARQUIVOS DO MIAMI METRO: ESCOLHA O CASO =====\n");
    for (i = 0; i < NUM_CASOS; i++) {
        printf("%d - %s\n    %s\n", i + 1, casos[i].titulo, casos[i].descricao);
    }
    printf("0 - Encerrar programa\nEscolha: ");
    opcao = lerOpcao(0, NUM_CASOS);
    return opcao - 1;       /* 0 (sair) vira -1 */
}

/* Conta quantas evidencias ja foram coletadas. */
int contarEvidencias(Evidencia evidencias[]) {
    int i, total = 0;
    for (i = 0; i < NUM_EVIDENCIAS; i++) {
        total += evidencias[i].descoberta;
    }
    return total;
}

/* Mostra a ficha dos suspeitos. */
void listarSuspeitos(Suspeito suspeitos[]) {
    int i;
    printf("\n===== SUSPEITOS =====\n");
    for (i = 0; i < NUM_SUSPEITOS; i++) {
        printf("%d - %s\n", i + 1, suspeitos[i].nome);
        printf("    Profissao: %s | Departamento: %s\n",
               suspeitos[i].profissao, suspeitos[i].departamento);
        printf("    Nivel de acesso: %d | Turno: %s\n",
               suspeitos[i].nivelAcesso, suspeitos[i].turno);
    }
}

/* Mostra a matriz 2x2 dos locais: [0] nao investigado, [1] investigado.
 * 'caso' e recebido por VALOR (copia) apenas para ler os nomes. */
void mostrarMapa(int mapa[2][2], Caso caso) {
    printf("\n===== MAPA DA INVESTIGACAO: %s =====\n", caso.titulo);
    printf("1 - %-22s [%d]   2 - %-22s [%d]\n",
           caso.locais[0], mapa[0][0], caso.locais[1], mapa[0][1]);
    printf("3 - %-22s [%d]   4 - %-22s [%d]\n",
           caso.locais[2], mapa[1][0], caso.locais[3], mapa[1][1]);
    printf("0 = nao investigado | 1 = investigado\n");
}

/* Investiga um local. Primeira visita gasta 1 tentativa e libera a proxima
 * evidencia da fila; visita repetida nao gasta nada.
 * 'tentativas' e recebido por ENDERECO: a funcao altera a variavel da main. */
void investigarLocal(int mapa[2][2], Caso caso, Evidencia evidencias[], int *tentativas) {
    int local, linha, coluna, proxima;

    if (*tentativas == 0) {
        printf("\nSem tentativas! Analise as evidencias e faca sua acusacao.\n");
        return;
    }

    mostrarMapa(mapa, caso);
    printf("Qual local investigar (1 a 4)? ");
    local = lerOpcao(1, 4);

    /* Converte o numero do local (1 a 4) em posicao da matriz 2x2. */
    linha = (local - 1) / 2;
    coluna = (local - 1) % 2;

    if (mapa[linha][coluna] == 1) {
        printf("\nVoce ja investigou %s. Nenhuma tentativa perdida.\n", caso.locais[local - 1]);
        return;
    }

    mapa[linha][coluna] = 1;            /* atualiza a matriz */
    (*tentativas)--;                    /* altera o valor original */

    proxima = contarEvidencias(evidencias);     /* 0 = primeira evidencia */
    evidencias[proxima].descoberta = 1;

    printf("\nVoce investigou: %s\n", caso.locais[local - 1]);
    printf("EVIDENCIA %d ENCONTRADA: %s\n", proxima + 1, evidencias[proxima].nome);
    printf("Use a opcao 4 para analisa-la no laboratorio.\n");
}

/* Lista as evidencias ja coletadas, com a descricao completa. */
void analisarEvidencias(Evidencia evidencias[]) {
    int i, total = 0;

    printf("\n===== ANALISE DE EVIDENCIAS =====\n");
    for (i = 0; i < NUM_EVIDENCIAS; i++) {
        if (evidencias[i].descoberta == 1) {
            total++;
            printf("%d) %s\n   %s\n", i + 1, evidencias[i].nome, evidencias[i].descricao);
        }
    }
    if (total == 0) {
        printf("Nenhuma evidencia coletada ainda. Investigue os locais!\n");
    }
}

/* Relatorio do Masuka. So conclui a pericia com as 4 evidencias.
 * Nao recebe o culpado: nunca revela o nome antes da acusacao. */
void relatorioForense(Evidencia evidencias[], Caso caso, int tentativas, char vitima[]) {
    int i, coletadas = contarEvidencias(evidencias);

    printf("\n===== RELATORIO FORENSE (por Vince Masuka) =====\n");
    printf("Caso: %s\nVitima: %s.\n", caso.titulo, vitima);
    printf("Evidencias coletadas: %d de %d | Tentativas restantes: %d\n",
           coletadas, NUM_EVIDENCIAS, tentativas);

    if (coletadas < NUM_EVIDENCIAS) {
        printf("Investigacao incompleta: sao necessarias quatro evidencias para concluir a pericia.\n");
        return;
    }

    printf("Pericia concluida. Resumo das evidencias:\n");
    for (i = 0; i < NUM_EVIDENCIAS; i++) {
        printf(" %d) %s\n", i + 1, evidencias[i].descricao);
    }
    printf("Masuka: \"Juntas, as quatro evidencias apontam para um unico suspeito.\"\n");
    printf("Compare com as fichas (opcao 1) e faca sua acusacao.\n");
}

/* Revela quem era o culpado, com um final dramatico para cada suspeito.
 * Os indices sao recebidos por VALOR. */
void revelarCulpado(int indiceCaso, int indiceCulpado, Suspeito suspeitos[]) {
    const char *finais[NUM_CASOS][NUM_SUSPEITOS] = {
        {"Rudy Cooper, o namorado de Debra, era Brian Moser: o irmao de sangue de Dexter.\nEle nunca quis matar Dexter. Queria uma familia.",
         "O psicologo conhecia a mente de todos. Inclusive a propria.",
         "O guarda da pista vigiava o gelo... e a policia. Aqui, ele era mais do que uma pista falsa.",
         "A recepcionista do hotel via todo mundo entrar e sair. Ninguem desconfiou dela."},
        {"O sargento que todos temiam tinha as provas no proprio carro. Desta vez, ninguem o incriminou.",
         "A tenente que defendia Doakes escondia bem mais do que contatos com o FBI.",
         "Doakes tinha razao desde o inicio: o Acougueiro era Dexter Morgan.\nDexter: \"Esta noite, o Passageiro Sombrio dirige.\"",
         "A madrinha do grupo de apoio escondia fogo e segredos. Ela sempre esteve perto demais."}
    };

    printf("\n>>> O CULPADO ERA: %s <<<\n", suspeitos[indiceCulpado].nome);
    printf("%s\n", finais[indiceCaso][indiceCulpado]);
}

/* Pede o suspeito e devolve 1 se acertou o culpado, 0 se errou. */
int acusar(Suspeito suspeitos[], int indiceCaso, int indiceCulpado) {
    int escolha, acertou;

    listarSuspeitos(suspeitos);
    printf("Quem e o culpado (1 a %d)? ", NUM_SUSPEITOS);
    escolha = lerOpcao(1, NUM_SUSPEITOS) - 1;

    acertou = (escolha == indiceCulpado);
    if (acertou) {
        printf("\nParabens! Voce prendeu o culpado. Caso resolvido!\n");
    } else {
        printf("\nAcusacao incorreta. Voce perdeu! O culpado escapou...\n");
    }
    revelarCulpado(indiceCaso, indiceCulpado, suspeitos);
    return acertou;
}

/* Imprime o menu principal. */
void mostrarMenu(int tentativas, Caso caso) {
    printf("\n=== DEXTER: MIAMI METRO - ARQUIVOS FORENSES ===\n");
    printf("Caso: %s | Tentativas restantes: %d\n", caso.titulo, tentativas);
    printf("1 - Consultar suspeitos\n");
    printf("2 - Visualizar mapa da investigacao\n");
    printf("3 - Investigar cena de crime\n");
    printf("4 - Analisar evidencias\n");
    printf("5 - Consultar relatorio forense\n");
    printf("6 - Acusar suspeito\n");
    printf("7 - Escolher outro caso\n");
    printf("0 - Encerrar programa\n");
    printf("Escolha: ");
}

/* ===================== 6. FUNCAO PRINCIPAL ===================== */
int main(void) {
    Suspeito suspeitos[NUM_SUSPEITOS];      /* vetor de structs */
    Caso casos[NUM_CASOS];                  /* vetor de structs */
    Evidencia evidencias[NUM_EVIDENCIAS];   /* vetor de structs */
    int mapa[2][2];                         /* matriz: locais investigados */
    int culpadosUsados[NUM_CASOS][NUM_SUSPEITOS] = {{0}};   /* matriz: culpados ja sorteados */
    char vitima[80];                        /* vitima sorteada da partida */
    int tentativas, indiceCaso, indiceCulpado, opcao;

    srand((unsigned)time(NULL));
    carregarCasos(casos);

    printf("Bem-vindo ao Miami Metro Police Department!\n");
    printf("Voce e o novo investigador forense, ao lado de Debra, Angel e Masuka.\n");

    /* Repete: escolhe um caso, joga, e volta para a escolha de casos. */
    while ((indiceCaso = escolherCaso(casos)) != -1) {
        prepararPartida(mapa, &tentativas, &indiceCulpado, evidencias, suspeitos, indiceCaso,
                        culpadosUsados[indiceCaso], vitima);

        printf("\nNOVO CASO: %s\n%s\n", casos[indiceCaso].titulo, casos[indiceCaso].descricao);
        printf("Vitima: %s.\n", vitima);
        printf("Voce tem %d investigacoes. Descubra o culpado!\n", tentativas);

        /* Repete o menu ate sair, acusar ou trocar de caso. */
        do {
            mostrarMenu(tentativas, casos[indiceCaso]);
            opcao = lerOpcao(0, 7);

            switch (opcao) {
                case 1:
                    listarSuspeitos(suspeitos);
                    break;
                case 2:
                    mostrarMapa(mapa, casos[indiceCaso]);
                    break;
                case 3:
                    investigarLocal(mapa, casos[indiceCaso], evidencias, &tentativas);
                    break;
                case 4:
                    analisarEvidencias(evidencias);
                    break;
                case 5:
                    relatorioForense(evidencias, casos[indiceCaso], tentativas, vitima);
                    break;
                case 6:
                    acusar(suspeitos, indiceCaso, indiceCulpado);
                    break;      /* acusacao encerra a partida */
                case 7:
                    printf("Voltando para a escolha de casos...\n");
                    break;
                case 0:
                    break;
            }
        } while (opcao != 0 && opcao != 6 && opcao != 7);

        if (opcao == 0) {
            break;      /* sair do programa */
        }
    }

    printf("Programa encerrado. Ate a proxima!\n");
    return 0;
}
