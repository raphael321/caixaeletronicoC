/*
 * Atividade: Caixa Eletrônico - Orientado a Objetos (em C)
 *
 * C não tem classes, então a orientação a objetos é simulada assim:
 *   - Classe          -> struct
 *   - Herança         -> a struct filha tem a struct base (Conta) como PRIMEIRO campo
 *   - Métodos virtuais-> tabela de ponteiros para função (vtable) dentro da Conta
 *   - Polimorfismo    -> conta_sacar() / conta_exibirDados() chamam a função da vtable,
 *                        que é diferente para ContaCorrente e ContaPoupanca
 *   - Classe abstrata -> não existe vtable de "Conta pura", então não dá para criar
 *                        uma Conta sozinha: só ContaCorrente ou ContaPoupanca
 *
 * Compilar: gcc -std=c99 -Wall -Wextra -o caixa_eletronico caixa_eletronico.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h> /* só para mostrar acentos corretamente no console do Windows */
#endif

#define TAM_NUMERO 20
#define TAM_TITULAR 80
#define TAM_LINHA 256

/* ============================================================
 *  Histórico de transações
 * ============================================================ */
typedef struct {
    char dataHora[20];
    char descricao[40];
    double valor;
    double saldoApos;
} Transacao;

typedef struct {
    Transacao *itens;
    size_t qtd;
    size_t capacidade;
} Historico;

static void historico_registrar(Historico *h, const char *descricao, double valor, double saldoApos)
{
    if (h->qtd == h->capacidade) {
        size_t novaCap = h->capacidade ? h->capacidade * 2 : 8;
        Transacao *novo = realloc(h->itens, novaCap * sizeof *novo);
        if (!novo) {
            fprintf(stderr, "Erro: memória insuficiente.\n");
            exit(EXIT_FAILURE);
        }
        h->itens = novo;
        h->capacidade = novaCap;
    }

    Transacao *t = &h->itens[h->qtd++];
    time_t agora = time(NULL);
    strftime(t->dataHora, sizeof t->dataHora, "%d/%m/%Y %H:%M:%S", localtime(&agora));
    snprintf(t->descricao, sizeof t->descricao, "%s", descricao);
    t->valor = valor;
    t->saldoApos = saldoApos;
}

static void historico_liberar(Historico *h)
{
    free(h->itens);
    h->itens = NULL;
    h->qtd = h->capacidade = 0;
}

/* ============================================================
 *  Classe abstrata Conta
 * ============================================================ */
typedef struct Conta Conta;

/* Métodos virtuais (sobrescritos pelas classes filhas) */
typedef struct {
    const char *nomeTipo;
    bool (*sacar)(Conta *self, double valor);
    void (*exibirDados)(const Conta *self);
} ContaVTable;

struct Conta {
    const ContaVTable *vtable; /* "ponteiro para a classe" -> permite polimorfismo */
    char numero[TAM_NUMERO];   /* - numero : string  */
    char titular[TAM_TITULAR]; /* - titular : string */
    double saldo;              /* - saldo : double   */
    Historico historico;       /* histórico de transações da conta */
};

/* "Construtor" da classe base: só é chamado pelos construtores das filhas */
static void conta_init(Conta *c, const ContaVTable *vt, const char *numero, const char *titular)
{
    c->vtable = vt;
    snprintf(c->numero, sizeof c->numero, "%s", numero);
    snprintf(c->titular, sizeof c->titular, "%s", titular);
    c->saldo = 0.0;
    c->historico = (Historico){0};
    historico_registrar(&c->historico, "Abertura de conta", 0.0, c->saldo);
}

/* + depositar(valor : double) : void   (igual para todas as contas) */
void conta_depositar(Conta *c, double valor)
{
    if (valor <= 0) {
        printf("Depósito inválido: o valor deve ser maior que zero.\n");
        return;
    }
    c->saldo += valor;
    historico_registrar(&c->historico, "Depósito", valor, c->saldo);
    printf("Depósito de R$ %.2f realizado. Saldo atual: R$ %.2f\n", valor, c->saldo);
}

/* + sacar(valor : double) : bool   (VIRTUAL: cada tipo de conta tem sua regra) */
bool conta_sacar(Conta *c, double valor)
{
    return c->vtable->sacar(c, valor);
}

/* + consultarSaldo() : double */
double conta_consultarSaldo(Conta *c)
{
    historico_registrar(&c->historico, "Consulta de saldo", 0.0, c->saldo);
    return c->saldo;
}

/* + exibirDados() : void   (VIRTUAL) */
void conta_exibirDados(const Conta *c)
{
    c->vtable->exibirDados(c);
}

/* Parte comum de exibirDados, reaproveitada pelas filhas (como chamar o método da base) */
static void conta_exibirDadosBase(const Conta *c)
{
    printf("  Tipo ......: %s\n", c->vtable->nomeTipo);
    printf("  Número ....: %s\n", c->numero);
    printf("  Titular ...: %s\n", c->titular);
    printf("  Saldo .....: R$ %.2f\n", c->saldo);
}

/* Imprime o texto e completa com espaços até 'largura' letras.
 * (printf("%-28s") conta bytes, e letras acentuadas ocupam 2 bytes em UTF-8) */
static void imprimirAlinhado(const char *texto, int largura)
{
    int letras = 0;
    for (const char *p = texto; *p; p++)
        if (((unsigned char)*p & 0xC0) != 0x80) /* ignora bytes de continuação UTF-8 */
            letras++;
    printf("%s", texto);
    for (; letras < largura; letras++)
        putchar(' ');
}

void conta_exibirHistorico(const Conta *c)
{
    const Historico *h = &c->historico;
    printf("Histórico da conta %s (%s):\n", c->numero, c->titular);
    printf("  %-19s  ", "Data/hora");
    imprimirAlinhado("Operação", 28);
    printf(" %12s %14s\n", "Valor", "Saldo após");
    for (size_t i = 0; i < h->qtd; i++) {
        const Transacao *t = &h->itens[i];
        printf("  %-19s  ", t->dataHora);
        imprimirAlinhado(t->descricao, 28);
        printf(" %12.2f %14.2f\n", t->valor, t->saldoApos);
    }
}

/* "Destrutor" */
void conta_destruir(Conta *c)
{
    if (!c) return;
    historico_liberar(&c->historico);
    free(c); /* funciona para as filhas porque Conta é o primeiro campo delas */
}

/* ============================================================
 *  Classe ContaCorrente : Conta
 * ============================================================ */
typedef struct {
    Conta base;                  /* herança */
    double limiteChequeEspecial; /* - limiteChequeEspecial : double */
} ContaCorrente;

/* + sacar(valor) : bool  -> pode usar o limite do cheque especial */
static bool contaCorrente_sacar(Conta *self, double valor)
{
    ContaCorrente *cc = (ContaCorrente *)self;

    if (valor <= 0) {
        printf("Saque inválido: o valor deve ser maior que zero.\n");
        return false;
    }
    double disponivel = self->saldo + cc->limiteChequeEspecial;
    if (valor > disponivel) {
        historico_registrar(&self->historico, "Saque NEGADO (sem limite)", valor, self->saldo);
        printf("Saque negado: disponível (saldo + cheque especial) = R$ %.2f\n", disponivel);
        return false;
    }

    self->saldo -= valor;
    historico_registrar(&self->historico, "Saque", valor, self->saldo);
    printf("Saque de R$ %.2f realizado. Saldo atual: R$ %.2f\n", valor, self->saldo);
    if (self->saldo < 0)
        printf("Atenção: você está usando R$ %.2f do cheque especial.\n", -self->saldo);
    return true;
}

/* + exibirDados() : void */
static void contaCorrente_exibirDados(const Conta *self)
{
    const ContaCorrente *cc = (const ContaCorrente *)self;
    conta_exibirDadosBase(self);
    printf("  Cheque esp.: R$ %.2f\n", cc->limiteChequeEspecial);
    printf("  Disponível : R$ %.2f\n", self->saldo + cc->limiteChequeEspecial);
}

static const ContaVTable VTABLE_CORRENTE = {
    "Conta Corrente", contaCorrente_sacar, contaCorrente_exibirDados
};

Conta *contaCorrente_criar(const char *numero, const char *titular, double limite)
{
    ContaCorrente *cc = malloc(sizeof *cc);
    if (!cc) return NULL;
    conta_init(&cc->base, &VTABLE_CORRENTE, numero, titular);
    cc->limiteChequeEspecial = limite;
    return &cc->base; /* devolve como Conta* (upcast) */
}

/* ============================================================
 *  Classe ContaPoupanca : Conta
 * ============================================================ */
typedef struct {
    Conta base;       /* herança */
    double taxaJuros; /* - taxaJuros : double  (em %, ex.: 0.5 = 0,5%) */
} ContaPoupanca;

/* + sacar(valor) : bool  -> só pode sacar o que tem de saldo */
static bool contaPoupanca_sacar(Conta *self, double valor)
{
    if (valor <= 0) {
        printf("Saque inválido: o valor deve ser maior que zero.\n");
        return false;
    }
    if (valor > self->saldo) {
        historico_registrar(&self->historico, "Saque NEGADO (sem saldo)", valor, self->saldo);
        printf("Saque negado: a poupança só permite sacar o saldo disponível (R$ %.2f).\n", self->saldo);
        return false;
    }

    self->saldo -= valor;
    historico_registrar(&self->historico, "Saque", valor, self->saldo);
    printf("Saque de R$ %.2f realizado. Saldo atual: R$ %.2f\n", valor, self->saldo);
    return true;
}

/* + exibirDados() : void */
static void contaPoupanca_exibirDados(const Conta *self)
{
    const ContaPoupanca *cp = (const ContaPoupanca *)self;
    conta_exibirDadosBase(self);
    printf("  Taxa juros : %.2f%%\n", cp->taxaJuros);
}

/* + aplicarJuros() : void  -> acrescenta o rendimento ao saldo */
void contaPoupanca_aplicarJuros(ContaPoupanca *cp)
{
    Conta *self = &cp->base;
    if (self->saldo <= 0) {
        printf("Não há saldo para render juros.\n");
        return;
    }
    double rendimento = self->saldo * cp->taxaJuros / 100.0;
    self->saldo += rendimento;

    char desc[40];
    snprintf(desc, sizeof desc, "Juros (%.2f%%)", cp->taxaJuros);
    historico_registrar(&self->historico, desc, rendimento, self->saldo);
    printf("Juros de %.2f%% aplicados: rendimento de R$ %.2f. Saldo atual: R$ %.2f\n",
           cp->taxaJuros, rendimento, self->saldo);
}

static const ContaVTable VTABLE_POUPANCA = {
    "Conta Poupança", contaPoupanca_sacar, contaPoupanca_exibirDados
};

Conta *contaPoupanca_criar(const char *numero, const char *titular, double taxaJuros)
{
    ContaPoupanca *cp = malloc(sizeof *cp);
    if (!cp) return NULL;
    conta_init(&cp->base, &VTABLE_POUPANCA, numero, titular);
    cp->taxaJuros = taxaJuros;
    return &cp->base;
}

/* "dynamic_cast": devolve a poupança ou NULL se a conta for de outro tipo */
ContaPoupanca *conta_comoPoupanca(Conta *c)
{
    return (c && c->vtable == &VTABLE_POUPANCA) ? (ContaPoupanca *)c : NULL;
}

/* ============================================================
 *  Banco (lista de contas)
 * ============================================================ */
typedef struct {
    Conta **contas;
    size_t qtd;
    size_t capacidade;
} Banco;

static Conta *banco_buscar(const Banco *b, const char *numero)
{
    for (size_t i = 0; i < b->qtd; i++)
        if (strcmp(b->contas[i]->numero, numero) == 0)
            return b->contas[i];
    return NULL;
}

static bool banco_adicionar(Banco *b, Conta *c)
{
    if (b->qtd == b->capacidade) {
        size_t novaCap = b->capacidade ? b->capacidade * 2 : 4;
        Conta **novo = realloc(b->contas, novaCap * sizeof *novo);
        if (!novo) return false;
        b->contas = novo;
        b->capacidade = novaCap;
    }
    b->contas[b->qtd++] = c;
    return true;
}

static void banco_liberar(Banco *b)
{
    for (size_t i = 0; i < b->qtd; i++)
        conta_destruir(b->contas[i]);
    free(b->contas);
    b->contas = NULL;
    b->qtd = b->capacidade = 0;
}

/* ============================================================
 *  Leitura segura do teclado
 *  (todas retornam false se a entrada acabar - EOF / Ctrl+Z)
 * ============================================================ */
static bool lerLinha(const char *prompt, char *buf, size_t tam)
{
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)tam, stdin))
        return false;

    size_t n = strcspn(buf, "\r\n");
    if (buf[n] == '\0' && n == tam - 1) { /* linha maior que o buffer: descarta o resto */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
    buf[n] = '\0';
    return true;
}

/* Lê texto não vazio (remove espaços nas pontas) */
static bool lerTexto(const char *prompt, char *destino, size_t tam)
{
    char linha[TAM_LINHA];
    for (;;) {
        if (!lerLinha(prompt, linha, sizeof linha))
            return false;
        char *ini = linha;
        while (*ini == ' ' || *ini == '\t') ini++;
        char *fim = ini + strlen(ini);
        while (fim > ini && (fim[-1] == ' ' || fim[-1] == '\t')) *--fim = '\0';

        if (*ini == '\0') {
            printf("Campo obrigatório. Tente novamente.\n");
            continue;
        }
        if (strlen(ini) >= tam) {
            printf("Texto muito longo (máximo %u caracteres). Tente novamente.\n", (unsigned)(tam - 1));
            continue;
        }
        snprintf(destino, tam, "%s", ini);
        return true;
    }
}

/* Lê número real; aceita vírgula ou ponto como separador decimal */
static bool lerDouble(const char *prompt, double *valor)
{
    char linha[TAM_LINHA];
    for (;;) {
        if (!lerLinha(prompt, linha, sizeof linha))
            return false;
        for (char *p = linha; *p; p++)
            if (*p == ',') *p = '.';

        char *fim;
        double v = strtod(linha, &fim);
        while (*fim == ' ' || *fim == '\t') fim++;
        if (fim != linha && *fim == '\0' && isfinite(v)) {
            *valor = v;
            return true;
        }
        printf("Valor inválido. Digite um número (ex.: 150,50).\n");
    }
}

static bool lerInteiro(const char *prompt, int *valor)
{
    char linha[TAM_LINHA];
    for (;;) {
        if (!lerLinha(prompt, linha, sizeof linha))
            return false;
        char *fim;
        long v = strtol(linha, &fim, 10);
        while (*fim == ' ' || *fim == '\t') fim++;
        if (fim != linha && *fim == '\0') {
            *valor = (int)v;
            return true;
        }
        printf("Opção inválida. Digite um número.\n");
    }
}

/* Pede o número da conta e devolve a conta (ou NULL) */
static Conta *selecionarConta(const Banco *b, bool *fimEntrada)
{
    char numero[TAM_NUMERO];
    if (b->qtd == 0) {
        printf("Nenhuma conta cadastrada ainda.\n");
        return NULL;
    }
    if (!lerTexto("Número da conta: ", numero, sizeof numero)) {
        *fimEntrada = true;
        return NULL;
    }
    Conta *c = banco_buscar(b, numero);
    if (!c)
        printf("Conta %s não encontrada.\n", numero);
    return c;
}

/* ============================================================
 *  Ações do menu
 * ============================================================ */
static bool menuCadastrar(Banco *b)
{
    int tipo;
    char numero[TAM_NUMERO], titular[TAM_TITULAR];

    printf("Tipo de conta:\n  1 - Conta Corrente\n  2 - Conta Poupança\n");
    if (!lerInteiro("Escolha: ", &tipo)) return false;
    if (tipo != 1 && tipo != 2) {
        printf("Tipo inválido.\n");
        return true;
    }

    if (!lerTexto("Número da conta: ", numero, sizeof numero)) return false;
    if (banco_buscar(b, numero)) {
        printf("Já existe uma conta com o número %s.\n", numero);
        return true;
    }
    if (!lerTexto("Nome do titular: ", titular, sizeof titular)) return false;

    Conta *nova;
    if (tipo == 1) {
        double limite;
        if (!lerDouble("Limite do cheque especial (R$): ", &limite)) return false;
        if (limite < 0) {
            printf("O limite não pode ser negativo.\n");
            return true;
        }
        nova = contaCorrente_criar(numero, titular, limite);
    } else {
        double taxa;
        if (!lerDouble("Taxa de juros (% por aplicação, ex.: 0,5): ", &taxa)) return false;
        if (taxa < 0) {
            printf("A taxa não pode ser negativa.\n");
            return true;
        }
        nova = contaPoupanca_criar(numero, titular, taxa);
    }

    if (!nova || !banco_adicionar(b, nova)) {
        conta_destruir(nova);
        printf("Erro: memória insuficiente.\n");
        return true;
    }
    printf("%s %s cadastrada para %s.\n", nova->vtable->nomeTipo, nova->numero, nova->titular);
    return true;
}

static void menuListar(const Banco *b)
{
    if (b->qtd == 0) {
        printf("Nenhuma conta cadastrada ainda.\n");
        return;
    }
    for (size_t i = 0; i < b->qtd; i++) {
        printf("--- Conta %u ---\n", (unsigned)(i + 1));
        conta_exibirDados(b->contas[i]); /* polimorfismo: cada tipo exibe do seu jeito */
    }
}

static bool menuDepositar(Banco *b)
{
    bool fim = false;
    Conta *c = selecionarConta(b, &fim);
    if (!c) return !fim;
    double valor;
    if (!lerDouble("Valor do depósito (R$): ", &valor)) return false;
    conta_depositar(c, valor);
    return true;
}

static bool menuSacar(Banco *b)
{
    bool fim = false;
    Conta *c = selecionarConta(b, &fim);
    if (!c) return !fim;
    double valor;
    if (!lerDouble("Valor do saque (R$): ", &valor)) return false;
    conta_sacar(c, valor); /* polimorfismo: regra muda conforme o tipo da conta */
    return true;
}

static bool menuConsultarSaldo(Banco *b)
{
    bool fim = false;
    Conta *c = selecionarConta(b, &fim);
    if (!c) return !fim;
    printf("Saldo da conta %s (%s): R$ %.2f\n", c->numero, c->titular, conta_consultarSaldo(c));
    return true;
}

static bool menuAplicarJuros(Banco *b)
{
    bool fim = false;
    Conta *c = selecionarConta(b, &fim);
    if (!c) return !fim;
    ContaPoupanca *cp = conta_comoPoupanca(c);
    if (!cp) {
        printf("A conta %s é uma %s: juros só podem ser aplicados na Conta Poupança.\n",
               c->numero, c->vtable->nomeTipo);
        return true;
    }
    contaPoupanca_aplicarJuros(cp);
    return true;
}

static bool menuHistorico(Banco *b)
{
    bool fim = false;
    Conta *c = selecionarConta(b, &fim);
    if (!c) return !fim;
    conta_exibirHistorico(c);
    return true;
}

/* ============================================================
 *  Programa principal
 * ============================================================ */
int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    Banco banco = {0};
    bool continuar = true;

    while (continuar) {
        int opcao;
        printf("\n========== CAIXA ELETRÔNICO ==========\n");
        printf("  1 - Cadastrar conta\n");
        printf("  2 - Listar contas\n");
        printf("  3 - Depositar\n");
        printf("  4 - Sacar\n");
        printf("  5 - Consultar saldo\n");
        printf("  6 - Aplicar juros (poupança)\n");
        printf("  7 - Ver histórico de transações\n");
        printf("  0 - Sair\n");
        printf("======================================\n");

        if (!lerInteiro("Opção: ", &opcao)) break;
        printf("\n");

        switch (opcao) {
        case 1: continuar = menuCadastrar(&banco); break;
        case 2: menuListar(&banco); break;
        case 3: continuar = menuDepositar(&banco); break;
        case 4: continuar = menuSacar(&banco); break;
        case 5: continuar = menuConsultarSaldo(&banco); break;
        case 6: continuar = menuAplicarJuros(&banco); break;
        case 7: continuar = menuHistorico(&banco); break;
        case 0: continuar = false; break;
        default: printf("Opção inválida.\n"); break;
        }
    }

    printf("\nEncerrando o caixa eletrônico. Até logo!\n");
    banco_liberar(&banco);
    return 0;
}
