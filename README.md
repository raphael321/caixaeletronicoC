# Caixa Eletrônico — Orientado a Objetos em C

Sistema de caixa eletrônico com **Conta Corrente** e **Conta Poupança**, usando
herança, classe abstrata, métodos virtuais e polimorfismo simulados em C.

## Como a orientação a objetos foi feita em C

| Conceito            | Em C                                                                 |
|---------------------|----------------------------------------------------------------------|
| Classe              | `struct`                                                             |
| Herança             | a struct filha tem `Conta base` como **primeiro campo**              |
| Métodos virtuais    | tabela de ponteiros para função (`ContaVTable`)                      |
| Polimorfismo        | `conta_sacar()` e `conta_exibirDados()` chamam a função da vtable    |
| Classe abstrata     | não existe vtable de `Conta` pura: só se cria corrente ou poupança   |

## Regras implementadas

- **Conta Corrente:** saque pode usar o limite do cheque especial.
- **Conta Poupança:** saque limitado ao saldo; `aplicarJuros()` soma o rendimento ao saldo.
- Depósito e consulta de saldo nos dois tipos.
- Todas as operações (inclusive saques negados) ficam no histórico de transações.

## Menu

```
1 - Cadastrar conta
2 - Listar contas
3 - Depositar
4 - Sacar
5 - Consultar saldo
6 - Aplicar juros (poupança)
7 - Ver histórico de transações
0 - Sair
```

## Compilar e executar

```bash
gcc -std=c99 -Wall -Wextra -o caixa_eletronico caixa_eletronico.c
./caixa_eletronico
```

No Windows, o executável gerado é `caixa_eletronico.exe`.
