#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- Estruturas ---------- */
typedef struct {
    char nome[30];
    char cor[10];
    int tropas;
} Territorio;

typedef struct {
    char cor[10];
    char* missao;   // armazenada dinamicamente
} Jogador;

/* ---------- Missões disponíveis ---------- */
const char* missoes[] = {
    "Conquistar 3 territorios seguidos",
    "Eliminar todas as tropas da cor vermelho",
    "Controlar ao menos 5 territorios",
    "Reduzir um inimigo a apenas 1 territorio",
    "Manter pelo menos 10 tropas em um unico territorio"
};
const int TOTAL_MISSOES = sizeof(missoes) / sizeof(missoes[0]);

/* ---------- Utilidades ---------- */
static void lerLinha(char *buf, size_t tam) {
    if (fgets(buf, (int)tam, stdin)) {
        buf[strcspn(buf, "\n")] = '\0';
    }
}

static int lerInteiro(const char *prompt, int min, int max) {
    char linha[64];
    long v;
    for (;;) {
        printf("%s", prompt);
        lerLinha(linha, sizeof(linha));
        char *end = NULL;
        v = strtol(linha, &end, 10);
        if (end != linha && *end == '\0' && v >= min && v <= max) {
            return (int)v;
        }
        printf("Entrada invalida. Digite um numero entre %d e %d.\n", min, max);
    }
}

/* ---------- Cadastro / Exibição ---------- */
void cadastrarTerritorios(Territorio* mapa, int n) {
    printf("\n=== Cadastro de Territorios ===\n");
    for (int i = 0; i < n; i++) {
        printf("\nTerritorio #%d\n", i);
        printf("Nome (ate 29 chars): ");
        lerLinha(mapa[i].nome, sizeof(mapa[i].nome));

        printf("Cor do exercito (ate 9 chars): ");
        lerLinha(mapa[i].cor, sizeof(mapa[i].cor));

        mapa[i].tropas = lerInteiro("Tropas (>=1): ", 1, 1000000);
    }
}

void exibirTerritorios(const Territorio* mapa, int n) {
    printf("\n=== Mapa Atual ===\n");
    printf("Idx | %-29s | %-9s | Tropas\n", "Nome", "Cor");
    printf("----+-------------------------------+-----------+--------\n");
    for (int i = 0; i < n; i++) {
        printf("%3d | %-29s | %-9s | %6d\n", i, mapa[i].nome, mapa[i].cor, mapa[i].tropas);
    }
}

/* ---------- Escolhas com validacao ---------- */
int escolherAtacante(const Territorio* mapa, int n, const char* corJogador) {
    puts("\nQuem pode atacar? Territorios do jogador com pelo menos 2 tropas.");
    int disponivel = 0;
    for (int i = 0; i < n; i++) {
        if (mapa[i].tropas >= 2 && strcmp(mapa[i].cor, corJogador) == 0) {
            printf("  [%d] %s (cor: %s, tropas: %d)\n", i, mapa[i].nome, mapa[i].cor, mapa[i].tropas);
            disponivel = 1;
        }
    }
    if (!disponivel) {
        puts("Nenhum territorio pode atacar.");
        return -1;
    }
    int idx;
    for (;;) {
        idx = lerInteiro("Escolha o indice do ATACANTE: ", 0, n - 1);
        if (mapa[idx].tropas >= 2 && strcmp(mapa[idx].cor, corJogador) == 0) break;
        puts("Territorio invalido. Escolha um que tenha sua cor e pelo menos 2 tropas.");
    }
    return idx;
}

int escolherDefensor(const Territorio* mapa, int n, int idxAtacante) {
    const char* corAtacante = mapa[idxAtacante].cor;
    puts("\nDefensores validos: territorios de COR DIFERENTE do atacante.");
    int disponivel = 0;
    for (int i = 0; i < n; i++) {
        if (i == idxAtacante) continue;
        if (strcmp(mapa[i].cor, corAtacante) != 0) {
            printf("  [%d] %s (cor: %s, tropas: %d)\n", i, mapa[i].nome, mapa[i].cor, mapa[i].tropas);
            disponivel = 1;
        }
    }
    if (!disponivel) {
        puts("Nenhum alvo disponivel (todas as areas sao suas).");
        return -1;
    }
    int idx;
    for (;;) {
        idx = lerInteiro("Escolha o indice do DEFENSOR: ", 0, n - 1);
        if (idx == idxAtacante) {
            puts("Um territorio nao pode atacar a si mesmo.");
            continue;
        }
        if (strcmp(mapa[idx].cor, corAtacante) == 0) {
            puts("Voce nao pode atacar um territorio da mesma cor.");
            continue;
        }
        break;
    }
    return idx;
}

/* ---------- Mecânica de ataque ---------- */
void atacar(Territorio* atacante, Territorio* defensor) {
    int dadoAtq = (rand() % 6) + 1;
    int dadoDef = (rand() % 6) + 1;

    printf("\n>>> Combate: %s (%s) ataca %s (%s)\n",
           atacante->nome, atacante->cor, defensor->nome, defensor->cor);
    printf("Dado atacante: %d | Dado defensor: %d\n", dadoAtq, dadoDef);

    if (dadoAtq > dadoDef) {
        printf("Resultado: VITORIA do atacante!\n");
        int mover = atacante->tropas / 2;
        if (mover < 1) mover = 1;
        if (mover >= atacante->tropas) mover = atacante->tropas - 1;

        strcpy(defensor->cor, atacante->cor);
        defensor->tropas = mover;
        atacante->tropas -= mover;

        printf("O territorio '%s' foi conquistado!\n", defensor->nome);
        printf("Tropas movidas: %d. '%s' agora tem %d tropas; '%s' fica com %d.\n",
               mover, defensor->nome, defensor->tropas, atacante->nome, atacante->tropas);
    } else {
        printf("Resultado: DEFESA bem-sucedida.\n");
        if (atacante->tropas > 1) {
            atacante->tropas -= 1;
            printf("O atacante perde 1 tropa e fica com %d.\n", atacante->tropas);
        }
    }
}

/* ---------- Missoes ---------- */
void atribuirMissao(char* destino, const char* missoes[], int totalMissoes) {
    int idx = rand() % totalMissoes;
    strcpy(destino, missoes[idx]);
}

int verificarMissao(const char* missao, Territorio* mapa, int n, const char* corJogador) {
    if (strcmp(missao, "Conquistar 3 territorios seguidos") == 0) {
        int count = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(mapa[i].cor, corJogador) == 0) count++;
        return count >= 3;
    }
    if (strcmp(missao, "Eliminar todas as tropas da cor vermelho") == 0) {
        for (int i = 0; i < n; i++)
            if (strcmp(mapa[i].cor, "vermelho") == 0) return 0;
        return 1;
    }
    if (strcmp(missao, "Controlar ao menos 5 territorios") == 0) {
        int count = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(mapa[i].cor, corJogador) == 0) count++;
        return count >= 5;
    }
    if (strcmp(missao, "Reduzir um inimigo a apenas 1 territorio") == 0) {
        for (int i = 0; i < n; i++) {
            if (strcmp(mapa[i].cor, corJogador) != 0) {
                const char* corAlvo = mapa[i].cor;
                int count = 0;
                for (int j = 0; j < n; j++)
                    if (strcmp(mapa[j].cor, corAlvo) == 0) count++;
                if (count == 1) return 1;
            }
        }
        return 0;
    }
    if (strcmp(missao, "Manter pelo menos 10 tropas em um unico territorio") == 0) {
        for (int i = 0; i < n; i++)
            if (strcmp(mapa[i].cor, corJogador) == 0 && mapa[i].tropas >= 10) return 1;
        return 0;
    }
    return 0;
}

/* ---------- Liberação ---------- */
void liberarTudo(Territorio* mapa, Jogador* jogadores, int numJogadores) {
    free(mapa);
    for (int i = 0; i < numJogadores; i++) {
        free(jogadores[i].missao);
    }
    free(jogadores);
}

/* ---------- Programa principal ---------- */
int main(void) {
    srand((unsigned)time(NULL));

    printf("=== WAR - Com Missoes ===\n");
    int n = lerInteiro("Quantos territorios existem no mapa? ", 1, 1000);

    Territorio* mapa = (Territorio*)calloc((size_t)n, sizeof(Territorio));
    if (!mapa) {
        fprintf(stderr, "Falha ao alocar memoria para territorios.\n");
        return 1;
    }

    cadastrarTerritorios(mapa, n);
    exibirTerritorios(mapa, n);

    int numJogadores = lerInteiro("\nQuantos jogadores? ", 1, 10);
    Jogador* jogadores = calloc(numJogadores, sizeof(Jogador));
    if (!jogadores) {
        fprintf(stderr, "Falha ao alocar memoria para jogadores.\n");
        free(mapa);
        return 1;
    }

    for (int i = 0; i < numJogadores; i++) {
        printf("\n=== Jogador %d ===\n", i+1);
        printf("Digite a cor que representara este jogador: ");
        lerLinha(jogadores[i].cor, sizeof(jogadores[i].cor));

        jogadores[i].missao = malloc(200);
        atribuirMissao(jogadores[i].missao, missoes, TOTAL_MISSOES);
        printf("Missao secreta atribuida!\n");
    }

    int turno = 0;
    for (;;) {
        Jogador* atual = &jogadores[turno % numJogadores];
        printf("\n--- Turno do Jogador %d (%s) ---\n", turno % numJogadores + 1, atual->cor);

        int idxAtq = escolherAtacante(mapa, n, atual->cor);
        if (idxAtq >= 0) {
            int idxDef = escolherDefensor(mapa, n, idxAtq);
            if (idxDef >= 0) {
                atacar(&mapa[idxAtq], &mapa[idxDef]);
                exibirTerritorios(mapa, n);
            }
        }

        /* Checa missoes */
        for (int i = 0; i < numJogadores; i++) {
            if (verificarMissao(jogadores[i].missao, mapa, n, jogadores[i].cor)) {
                printf("\n🎉 O jogador %d (%s) venceu! Missao cumprida: %s\n",
                       i+1, jogadores[i].cor, jogadores[i].missao);
                liberarTudo(mapa, jogadores, numJogadores);
                return 0;
            }
        }

        turno++;
    }

    liberarTudo(mapa, jogadores, numJogadores);
    return 0;
}
