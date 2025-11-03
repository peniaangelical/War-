
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    char nome[30];
    char cor[10];
    int tropas;
} Territorio;

/* ---------- Assinaturas ---------- */
void cadastrarTerritorios(Territorio* mapa, int n);
void exibirTerritorios(const Territorio* mapa, int n);
int  escolherAtacante(const Territorio* mapa, int n);
int  escolherDefensor(const Territorio* mapa, int n, int idxAtacante);
void atacar(Territorio* atacante, Territorio* defensor);
void liberarMemoria(Territorio* mapa);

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
        printf("Entrada inválida. Digite um número entre %d e %d.\n", min, max);
    }
}

/* ---------- Cadastro / Exibição ---------- */
void cadastrarTerritorios(Territorio* mapa, int n) {
    printf("\n=== Cadastro de Territórios ===\n");
    for (int i = 0; i < n; i++) {
        printf("\nTerritório #%d\n", i);
        printf("Nome (até 29 chars): ");
        lerLinha(mapa[i].nome, sizeof(mapa[i].nome));

        printf("Cor do exército (até 9 chars): ");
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

/* ---------- Escolhas com validação ---------- */
int escolherAtacante(const Territorio* mapa, int n) {
    puts("\nQuem pode atacar? Territórios com pelo menos 2 tropas.");
    for (int i = 0; i < n; i++) {
        if (mapa[i].tropas >= 2) {
            printf("  [%d] %s (cor: %s, tropas: %d)\n", i, mapa[i].nome, mapa[i].cor, mapa[i].tropas);
        }
    }
    int idx;
    for (;;) {
        idx = lerInteiro("Escolha o índice do ATACANTE: ", 0, n - 1);
        if (mapa[idx].tropas >= 2) break;
        puts("Este território não tem tropas suficientes (mínimo 2). Escolha outro.");
    }
    return idx;
}

int escolherDefensor(const Territorio* mapa, int n, int idxAtacante) {
    const char* corAtacante = mapa[idxAtacante].cor;
    puts("\nDefensores válidos: territórios de COR DIFERENTE do atacante.");
    int disponivel = 0;
    for (int i = 0; i < n; i++) {
        if (i == idxAtacante) continue;
        if (strcmp(mapa[i].cor, corAtacante) != 0) {
            printf("  [%d] %s (cor: %s, tropas: %d)\n", i, mapa[i].nome, mapa[i].cor, mapa[i].tropas);
            disponivel = 1;
        }
    }
    if (!disponivel) {
        puts("Nenhum alvo disponível (todas as áreas são suas).");
        return -1;
    }
    int idx;
    for (;;) {
        idx = lerInteiro("Escolha o índice do DEFENSOR: ", 0, n - 1);
        if (idx == idxAtacante) {
            puts("Um território não pode atacar a si mesmo. Tente outro.");
            continue;
        }
        if (strcmp(mapa[idx].cor, corAtacante) == 0) {
            puts("Você não pode atacar um território da mesma cor. Tente outro.");
            continue;
        }
        break;
    }
    return idx;
}

/* ---------- Mecânica de ataque ---------- */
void atacar(Territorio* atacante, Territorio* defensor) {
    /* Simula um dado (1 a 6) para cada lado e resolve o combate.
       - Vitória do atacante: defensor muda de cor para a do atacante e
         recebe metade das tropas do atacante (transferência).
         Observação: movemos as tropas. Pelo menos 1 tropa é transferida.
       - Derrota do atacante: atacante perde 1 tropa. */
    int dadoAtq = (rand() % 6) + 1;
    int dadoDef = (rand() % 6) + 1;

    printf("\n>>> Combate: %s (%s) ataca %s (%s)\n",
           atacante->nome, atacante->cor, defensor->nome, defensor->cor);
    printf("Dado atacante: %d | Dado defensor: %d\n", dadoAtq, dadoDef);

    if (dadoAtq > dadoDef) {
        printf("Resultado: VITÓRIA do atacante!\n");
        /* transfere controle e metade das tropas do atacante para o território conquistado */
        int mover = atacante->tropas / 2;
        if (mover < 1) mover = 1;           /* garante ao menos 1 tropa de ocupação */
        if (mover >= atacante->tropas) mover = atacante->tropas - 1; /* mantém 1 no território original */

        strcpy(defensor->cor, atacante->cor);
        defensor->tropas = mover;
        atacante->tropas -= mover;

        printf("O território '%s' foi conquistado!\n", defensor->nome);
        printf("Tropas movidas: %d. '%s' agora tem %d tropas; '%s' fica com %d.\n",
               mover, defensor->nome, defensor->tropas, atacante->nome, atacante->tropas);
    } else {
        printf("Resultado: DEFESA bem-sucedida do defensor.\n");
        if (atacante->tropas > 1) {
            atacante->tropas -= 1;
            printf("O atacante perde 1 tropa e fica com %d.\n", atacante->tropas);
        } else {
            printf("O atacante já está no mínimo (1 tropa). Nenhuma remoção adicional.\n");
        }
    }
}

/* ---------- Liberação ---------- */
void liberarMemoria(Territorio* mapa) {
    free(mapa);
}

/* ---------- Programa principal ---------- */
int main(void) {
    srand((unsigned)time(NULL));

    printf("=== War - A guerra nunca muda ===\n");
    int n = lerInteiro("Quantos territórios existem no mapa? ", 1, 1000);

    /* Use calloc para inicializar a zero; poderia ser malloc também */
    Territorio* mapa = (Territorio*)calloc((size_t)n, sizeof(Territorio));
    if (!mapa) {
        fprintf(stderr, "Falha ao alocar memória para %d territórios.\n", n);
        return 1;
    }

    cadastrarTerritorios(mapa, n);
    exibirTerritorios(mapa, n);

    for (;;) {
        printf("\n--- Fase de Ataque ---\n");
        int idxAtq = escolherAtacante(mapa, n);
        int idxDef = escolherDefensor(mapa, n, idxAtq);
        if (idxDef < 0) {
            puts("Voltando ao menu; não há alvos.");
        } else {
            atacar(&mapa[idxAtq], &mapa[idxDef]);
            exibirTerritorios(mapa, n);
        }

        char resp[8];
        printf("\nDeseja realizar outro ataque? (s/n): ");
        lerLinha(resp, sizeof(resp));
        if (resp[0] != 's' && resp[0] != 'S') {
            break;
        }
    }

    liberarMemoria(mapa);
    puts("\nMemória liberada. Até a próxima!");
    return 0;
}
