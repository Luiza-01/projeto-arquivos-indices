#define __USE_MINGW_ANSI_STDIO 1 //para %lld do printf e scanf

#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include<string.h>
#include<time.h>

#define TAM_BLOCO 4096 			//tamanho do bloco do Ã­ndice
#define TAM_REG_PROD 105		//tamanho de um registro de produto
#define TAM_REG_EVENTO 113		//tamanho de um registro de evento
#define TAM_REG_IND_PROD 8		//tamanho de um registro do indice de produto
#define TAM_REG_IND_EVENTO 16	//tamanho de um registro do indice de evento
#define QTD_PROD_ARQ 206876		//quantidade de registros de produto no arquivo
#define QTD_EVEN_ARQ 109950743	//quantidade de registros de produto no arquivo

#define TAM_HASH 200000        
//#define TAM_HASH 10000000
#define GRAU_ARV 4

// ************STRUCTS************

typedef struct produto {
    long int id_produto;
    double preco;
    char marca[21];
    char categoria[50];
    long long prox;             //no arquivo, sem prox = 0
    bool excluido;
} PRODUTO;

typedef struct evento {
    long long id_evento;
    char id_sessao[37];
    long int id_user;
    char tipo_sessao[17];
    char horario[24];
    long long prox;				//no arquivo, sem prox = 0
    bool excluido;
} EVENTO;

typedef struct indice_prod{
    long chave;
    long endereco; //endereco do primeiro registro do bloco
}INDICE_PROD;

typedef struct indice_evento{
    long long chave;
    long long endereco; //endereco do primeiro registro do bloco
}INDICE_EVENTO;

typedef struct no_lista{
	long chave;
	long long endereco;	
	struct no_lista *ant, *prox;
}NODO_LISTA;

typedef struct NodoArvore {
    
    long* chaves;
    long* enderecos;
    int grau;
    struct NodoArvore** filhos;
    int qtd_chaves;
    bool eh_folha;
    struct NodoArvore* prox;
    
} NodoArvore;

typedef struct Arvore {
    NodoArvore* raiz;
    int grau;
} Arvore;

//************PESQUISAS BINARIAS************

//retorna numero do registro
long long pesquisa_binaria_arquivo(long long fim, int tam_registro, FILE *f, int tipo_arquivo, long long procurado){
    long long inicio = 0, meio, chave, prox;
	long long endereco_anterior = -1, prox_anterior = 0;
    bool excluido;
    while(inicio <= fim){
		meio = inicio + (fim - inicio) / 2;  // para nÃ£o ocorrer overflow, essa forma e mais segura 
		long long endereco = meio * tam_registro;
		
		if(_fseeki64(f, endereco, SEEK_SET) != 0){ //fseek que aceita 64 bits (devido ao long long)
			return -1;
		} 
        
		if(tipo_arquivo == 0){       //produto
            PRODUTO prod;
            if(fread(&prod, sizeof(PRODUTO), 1, f) != 1) 
				return -1;
            chave = prod.id_produto;
            prox = prod.prox;
            excluido = prod.excluido;
        }else if(tipo_arquivo == 1){ //evento
                EVENTO evento;
                if(fread(&evento, sizeof(EVENTO), 1, f) != 1) 
					return -1;
                chave = evento.id_evento;
                prox = evento.prox;
                excluido = evento.excluido;
        }else
            return -1;
        if(chave == procurado){
        	if(excluido)                        
                return -1;
            return endereco;
        }
        else if(chave < procurado){
        	endereco_anterior = endereco;
        	prox_anterior = prox;
            inicio = meio + 1;   
        }
        else 
            fim = meio - 1;
    }
    
    //verifica se nao esta na parte nao ordenada
    
    if(endereco_anterior == -1)
    	return -1;
    	
    prox = prox_anterior;
    while(prox != 0){
    	long long endereco_atual = prox;
    	
    	if(_fseeki64(f, endereco_atual, SEEK_SET) != 0)
    		return -1;
    	if(tipo_arquivo == 0){
            PRODUTO produto;
            if(fread(&produto, sizeof(PRODUTO), 1, f) != 1)
				return -1;
            chave = produto.id_produto;
            prox = produto.prox;
            excluido = produto.excluido;
        }else{
            EVENTO evento;
            if(fread(&evento, sizeof(EVENTO), 1, f) != 1)
				return -1;
            chave = evento.id_evento;
            prox = evento.prox;
            excluido = evento.excluido;
        }
        if(chave == procurado){
        	if(excluido)
        		return -1;
            return endereco_atual;
        }
        if(chave > procurado)
            return -1;  
    }
    return -1;
}

long long pesquisa_binaria_indice(long long fim, int tam_registro, FILE *f, int tipo_arquivo, long long procurado){
    long long inicio = 0, meio, deslocamento_meio;
    long long endereco_bloco = -1;
    
    while(inicio <= fim){
        meio = inicio + (fim - inicio) / 2;  // para nÃ£o ocorrer overflow, essa forma e mais segura 
		deslocamento_meio = meio * tam_registro;
		_fseeki64(f, deslocamento_meio, SEEK_SET); //fseek que aceita 64 bits (devido ao long long)
        long long chave, endereco;
        
        if(tipo_arquivo == 0){ //indice produto
            INDICE_PROD ind_prod;
            fread(&ind_prod, sizeof(INDICE_PROD), 1, f);
            chave = ind_prod.chave;
            endereco = ind_prod.endereco;
        }else if(tipo_arquivo == 1){ //indice evento
                INDICE_EVENTO ind_evento;
                fread(&ind_evento, sizeof(INDICE_EVENTO), 1, f);
                chave = ind_evento.chave;
                endereco = ind_evento.endereco;
        }else
            return -1;
            
        if(chave <= procurado){
            endereco_bloco = endereco;
            inicio = meio + 1;
        }
        else 
            fim = meio - 1;
    }
    return endereco_bloco;
}

//************ ESCRITA ************

void escreve_produto(PRODUTO prod){
    printf("\n");
    printf("ID: %ld ", prod.id_produto);
    printf("PRECO: %f ", prod.preco);
    printf("MARCA: %s ", prod.marca);
    printf("CATEGORIA: %s", prod.categoria);
    printf("\n");
}
void escreve_evento(EVENTO evento){
    printf("\n");
    printf("%lld ", evento.id_evento);
    printf("%s ", evento.horario);
    printf("%ld ", evento.id_user);
    printf("%s ", evento.id_sessao);
    printf("%s", evento.tipo_sessao);
    printf("\n");
}

//************CRIACAO DE INDICES************

void cria_indice_prod(FILE *f){
    FILE *f_ind = fopen("indice_produto.bin", "wb");
    if(f_ind == NULL){
        printf("Arquivo de indice nao criado!\n");
        return;
    }
    _fseeki64(f, 0, SEEK_SET);
    PRODUTO produto;
    long posicao_atual = 0;
    while(posicao_atual < QTD_PROD_ARQ && fread(&produto, sizeof(produto), 1, f) == 1){
        fgetc(f);   //consome com o \n, que estÃ¡ no arquivo, mas nÃ£o na estrutura PRODUTO
        if(posicao_atual % TAM_BLOCO == 0){
            INDICE_PROD ind;
            ind.chave = produto.id_produto;
            ind.endereco = posicao_atual * TAM_REG_PROD;
            fwrite(&ind, sizeof(ind), 1, f_ind);
        }
        posicao_atual++;
    }

    fclose(f_ind);
}

void cria_indice_evento(FILE *f){
    FILE *f_ind = fopen("indice_evento.bin", "wb");
    if(f_ind == NULL){
        printf("Arquivo de indice nao criado!\n");
        return;
    }
    _fseeki64(f, 0, SEEK_SET);
    EVENTO evento;
    long long posicao_atual = 0;
    while(posicao_atual < QTD_EVEN_ARQ && fread(&evento, sizeof(evento), 1, f) == 1){
        fgetc(f);   //consome com o \n, que estÃ¡ no arquivo, mas nÃ£o na estrutura PRODUTO
        if(posicao_atual % TAM_BLOCO == 0){
            INDICE_EVENTO ind;
            ind.chave = evento.id_evento;
            ind.endereco = posicao_atual * TAM_REG_EVENTO;
            fwrite(&ind, sizeof(ind), 1, f_ind);
        }
        posicao_atual++;
    }

    fclose(f_ind);
}


//************INDICE HASH************
//mistura bits e retorna posicao (32 bits)
//constantes foram escolhidas por quem a projetou, buscando boas propriedades de mistura de bits 
unsigned int funcao_hash(unsigned int chave){
	chave ^= chave >> 16; // desloca chave 16 posiÃ§Ãµes para a direita e faz um xor 
	chave *= 0x7feb352d;  //multiplica chave por constante
	chave ^= chave >> 15; // desloca chave 15 posiÃ§Ãµes para a direita e faz um xor 
	chave *= 0x846ca68b;  //multiplica chave por constante
	chave ^= chave >> 16; // desloca chave 16 posiÃ§Ãµes para a direita e faz um xor 
	return chave;
}

unsigned int pos_hash(long chave){
	return funcao_hash((unsigned int)chave) % TAM_HASH;	
}

//retorna 1 se adicionou, 0 caso contrario
int adiciona_na_lista(long chave, long long endereco, NODO_LISTA **tabela_hash){
	unsigned int pos = pos_hash(chave); //limita posicoes possiveis para o retorno da funcao
	
	NODO_LISTA *novo = malloc(sizeof(NODO_LISTA));	
	if(novo == NULL){
		printf("Erro ao alocar memoria!\n");
		return 0;	
	}
	
	novo->chave = chave;
	novo->endereco = endereco;
	novo->ant = NULL;
	novo->prox = tabela_hash[pos]; //insere no inicio
	
	if(tabela_hash[pos] != NULL)
		(tabela_hash[pos])->ant = novo;
	tabela_hash[pos] = novo;	  //vetor passa a apontar para o novo
	return 1;
}

//como chaves podem ser repetidas, precisa do endereco
//retorna 1 se adicionou, 0 caso contrario
int remove_nodo_indice(long chave, long long endereco, NODO_LISTA **tabela_hash){
	unsigned int pos = pos_hash(chave);
	
	NODO_LISTA *procurado = tabela_hash[pos];
	while(procurado != NULL){
		if(procurado->chave == chave && procurado->endereco == endereco){
			if(procurado->ant != NULL) 
				(procurado->ant)->prox = procurado->prox;
			else //procurado Ã© o primeiro nodo da lista
				tabela_hash[pos] = procurado->prox;
			if(procurado->prox != NULL)
				(procurado->prox)->ant = procurado->ant;
			free(procurado);
			return 1;
		}
		procurado = procurado->prox;		
	}
	return 0;
}

//quando ha insercao no inicio, precisa mudar endereco
int atualiza_endereco_indice(long chave, long long antigo, long long novo, NODO_LISTA **tabela_hash){
    NODO_LISTA *posicao = tabela_hash[pos_hash(chave)];
    while(posicao != NULL){
        if(posicao->chave == chave && posicao->endereco == antigo){
            posicao->endereco = novo;
            return 1;
        }
        posicao = posicao->prox;
    }
    return 0;
}

void cria_indice_hash_evento(NODO_LISTA **tabela_hash, FILE *f){
	EVENTO evento;
	long long pos = 0;
	_fseeki64(f, 0, SEEK_SET);
	while(fread(&evento, sizeof(EVENTO), 1, f) == 1){
		fgetc(f);
		if(!evento.excluido)
			adiciona_na_lista(evento.id_user, pos, tabela_hash);
		pos += TAM_REG_EVENTO;  
	}
}

//----------------BUSCAS INDICE HASH----------------

//busca todos os eventos de um user
void busca_eventos_usuario(FILE *f, NODO_LISTA **tabela_hash, long id_user){
    NODO_LISTA *procurado = tabela_hash[pos_hash(id_user)];
    int cont = 0;
    while(procurado != NULL){
        if(procurado->chave == id_user){ 
            EVENTO evento;
            _fseeki64(f, procurado->endereco, SEEK_SET);
            if(fread(&evento, sizeof(EVENTO), 1, f) == 1 && !evento.excluido){
                escreve_evento(evento);
                cont++;
            }
        }
        procurado = procurado->prox;
    }
    printf("\nTotal de eventos do usuario %ld: %d\n", id_user, cont);
}

//conta quantos eventos o user tem
int conta_eventos_usuario(NODO_LISTA **tabela_hash, long id_user){
    int cont = 0;
    NODO_LISTA *procurado = tabela_hash[pos_hash(id_user)];
    while(procurado != NULL){
        if(procurado->chave == id_user) 
			cont++;       
        procurado = procurado->prox;
    }
    return cont;
}

//mostra primeiros n usuarios no indice
void lista_usuarios_hash(NODO_LISTA **tabela_hash, long long n){
	long long mostrados = 0, i;
	for(i=0;i<TAM_HASH && mostrados < n;i++){
		NODO_LISTA *atual;
		for(atual = tabela_hash[i]; atual != NULL && mostrados < n; atual = atual->prox){
			printf("Bucket %lld | ID usuario %ld | Endereco %lld\n", i, atual->chave, atual->endereco);
			mostrados++;
		}
	}
}	
//procura user com mais eventos

//***************INDICE ÁRVORE B**********************
NodoArvore* criaNodo(int grau, bool eh_folha){
    NodoArvore* novoNodo = (NodoArvore*)malloc(sizeof(NodoArvore));
    novoNodo->grau = grau;
    novoNodo->eh_folha = eh_folha;
    novoNodo->chaves = (long*)malloc((2 * grau - 1) * sizeof(long));
    novoNodo->enderecos = (long*)malloc((2 * grau - 1) * sizeof(long));
    novoNodo->filhos = (NodoArvore**)malloc((2 * grau) * sizeof(NodoArvore*));
    novoNodo->qtd_chaves = 0;
    novoNodo->prox = NULL;
    return novoNodo;
}

Arvore* criaArvore(int grau){
    Arvore* arvore = (Arvore*)malloc(sizeof(Arvore));
    arvore->grau = grau;
    arvore->raiz = criaNodo(grau, true);
    return arvore;
}

long long pesquisa_arvore(NodoArvore* nodo, int alvo){
	
int i = 0;
    while(i < nodo->qtd_chaves && alvo >= nodo->chaves[i])
        i++;                                    // chaves[i-1] <= alvo < chaves[i]
    long long melhor = -1;
    if(i > 0)
        melhor = nodo->enderecos[i - 1];        // candidato neste no
    if(!nodo->eh_folha){
        long long sub = pesquisa_arvore(nodo->filhos[i], alvo);
        if(sub != -1)
            melhor = sub;                       // a subarvore tem chaves entre as duas, entao e melhor
    }
    return melhor;
}

void splitfilho(NodoArvore* pai, int i, NodoArvore* filho){
    int grau = filho->grau;
    NodoArvore* novoFilho = criaNodo(grau, filho->eh_folha);
    novoFilho->qtd_chaves = grau - 1;

    for (int j = 0; j < grau - 1; j++) {
        novoFilho->chaves[j] = filho->chaves[j + grau];
        novoFilho->enderecos[j] = filho->enderecos[j + grau];
    }

    if (!filho->eh_folha) {
        for (int j = 0; j < grau; j++) {
            novoFilho->filhos[j] = filho->filhos[j + grau];
        }
    }

    filho->qtd_chaves = grau - 1;

    for (int j = pai->qtd_chaves; j >= i + 1; j--) {
        pai->filhos[j + 1] = pai->filhos[j];
    }
    pai->filhos[i + 1] = novoFilho;

    for (int j = pai->qtd_chaves - 1; j >= i; j--) {
        pai->chaves[j + 1] = pai->chaves[j];
        pai->enderecos[j+1]= pai-> enderecos[j];
    }
    pai->chaves[i] = filho->chaves[grau - 1];
    pai->enderecos[i]= filho-> enderecos[grau-1];
    pai->qtd_chaves += 1;
}

void insercaoVazio(NodoArvore* nodo, long chave, long endereco){
    int i = nodo->qtd_chaves - 1;

    if (nodo->eh_folha) {
        while (i >= 0 && nodo->chaves[i] > chave) {
            nodo->chaves[i + 1] = nodo->chaves[i];
            nodo->enderecos[i + 1] = nodo->enderecos[i];
            i--;
        }
        nodo->enderecos[i + 1] = endereco;
        nodo->chaves[i + 1] = chave;
        nodo->qtd_chaves += 1;
    }
    else {
        while (i >= 0 && nodo->chaves[i] > chave) {
            i--;
        }
        i++;
        if (nodo->filhos[i]->qtd_chaves == 2 * nodo->grau - 1) {
            splitfilho(nodo, i, nodo->filhos[i]);
            if (nodo->chaves[i] < chave) {
                i++;
            }
        }
        insercaoVazio(nodo->filhos[i], chave, endereco);
    }
}

void insercao(Arvore* arvore, long chave, long endereco){
    NodoArvore* raiz = arvore->raiz;
    if (raiz->qtd_chaves == 2 * arvore->grau - 1) {
        NodoArvore* novaRaiz = criaNodo(arvore->grau, false);
        novaRaiz->filhos[0] = raiz;
        splitfilho(novaRaiz, 0, raiz);
        insercaoVazio(novaRaiz, chave, endereco);
        arvore->raiz = novaRaiz;
    }
    else {
        insercaoVazio(raiz, chave, endereco);
    }
}

//Funções auxiliares para remoção de chave

void apagaChaveHelper(NodoArvore* NodoArvore, int chave);
int encontraChave(NodoArvore* NodoArvore, int chave);
void tiraDaFolha(NodoArvore* NodoArvore, int index);
int getAnterior(NodoArvore* NodoArvore, int index);
void preenche(NodoArvore* NodoArvore, int index);
void pegaAntes(NodoArvore* NodoArvore, int index);
void pegaProx(NodoArvore* NodoArvore, int index);
void junta(NodoArvore* NodoArvore, int index);

void apagaChave(Arvore* arvore, int chave){
    NodoArvore* raiz = arvore->raiz;

    apagaChaveHelper(raiz, chave);

    if (raiz->qtd_chaves == 0 && !raiz->eh_folha) {
        arvore->raiz = raiz->filhos[0];
        free(raiz);
    }
}

void apagaChaveHelper(NodoArvore* NodoArvore, int chave){
    int index = encontraChave(
        NodoArvore, chave); 

    if (index < NodoArvore->qtd_chaves && NodoArvore->chaves[index] == chave) {
        if (NodoArvore->eh_folha) {
            tiraDaFolha(NodoArvore, index);
        }
        else {
            int anterior = getAnterior(NodoArvore, index);
            NodoArvore->chaves[index] = anterior;
            apagaChaveHelper(NodoArvore->filhos[index],
                            anterior);
        }
    }
    else {
        if (NodoArvore->eh_folha) {
            printf("chave %d Não encontrada na árvore\n",
                   chave);
            return;
        }
        bool ehUltimoFilho = (index == NodoArvore->qtd_chaves);
        if (NodoArvore->filhos[index]->qtd_chaves < NodoArvore->grau) {
            preenche(NodoArvore, index);
        }
        if (ehUltimoFilho && index > NodoArvore->qtd_chaves) {
            apagaChaveHelper(NodoArvore->filhos[index - 1], chave);
        }
        else {
            apagaChaveHelper(NodoArvore->filhos[index], chave);
        }
    }
}

int encontraChave(NodoArvore* NodoArvore, int chave){
    int index = 0;
    while (index < NodoArvore->qtd_chaves && chave > NodoArvore->chaves[index]) {
        index++;
    }
    return index;
}

void tiraDaFolha(NodoArvore* NodoArvore, int index){
    for (int i = index + 1; i < NodoArvore->qtd_chaves; ++i) {
        NodoArvore->chaves[i - 1] = NodoArvore->chaves[i];
    }
    NodoArvore->qtd_chaves--;
}

int getAnterior(NodoArvore* nodo, int index){
    NodoArvore* atual = nodo->filhos[index];
    while (!atual->eh_folha) {
        atual = atual->filhos[atual->qtd_chaves];
    }
    return atual->chaves[atual->qtd_chaves - 1];
}

void preenche(NodoArvore* NodoArvore, int index){
    if (index != 0 && NodoArvore->filhos[index - 1]->qtd_chaves >= NodoArvore->grau) {
        pegaAntes(NodoArvore, index);
    }
    else if (index != NodoArvore->qtd_chaves
             && NodoArvore->filhos[index + 1]->qtd_chaves >= NodoArvore->grau) {
        pegaProx(NodoArvore, index);
    }
    else {
        if (index != NodoArvore->qtd_chaves) {
            junta(NodoArvore, index);
        }
        else {
            junta(NodoArvore, index - 1);
        }
    }
}

void pegaAntes(NodoArvore* nodo, int index){
    NodoArvore* filho = nodo->filhos[index];
    NodoArvore* mano = nodo->filhos[index - 1];

    for (int i = filho->qtd_chaves - 1; i >= 0; --i) {
        filho->chaves[i + 1] = filho->chaves[i];
    }


    if (!filho->eh_folha) {
        for (int i = filho->qtd_chaves; i >= 0; --i) {
            filho->filhos[i + 1] = filho->filhos[i];
        }
    }

    filho->chaves[0] = nodo->chaves[index - 1];

    if (!filho->eh_folha) {
        filho->filhos[0] = mano->filhos[mano->qtd_chaves];
    }

    nodo->chaves[index - 1] = mano->chaves[mano->qtd_chaves - 1];

    filho->qtd_chaves += 1;
    mano->qtd_chaves -= 1;
}

void pegaProx(NodoArvore* nodo, int index){
    NodoArvore* filho = nodo->filhos[index];
    NodoArvore* mano = nodo->filhos[index + 1];

    filho->chaves[(filho->qtd_chaves)] = nodo->chaves[index];

    if (!filho->eh_folha) {
        filho->filhos[(filho->qtd_chaves) + 1]
            = mano->filhos[0];
    }

    nodo->chaves[index] = mano->chaves[0];

    for (int i = 1; i < mano->qtd_chaves; ++i) {
        mano->chaves[i - 1] = mano->chaves[i];
    }

    if (!mano->eh_folha) {
        for (int i = 1; i <= mano->qtd_chaves; ++i) {
            mano->filhos[i - 1] = mano->filhos[i];
        }
    }

    filho->qtd_chaves += 1;
    mano->qtd_chaves -= 1;
}

void junta(NodoArvore* nodo, int index){
    NodoArvore* filho = nodo->filhos[index];
    NodoArvore* mano = nodo->filhos[index + 1];

    filho->chaves[filho->qtd_chaves] = nodo->chaves[index];

    if (!filho->eh_folha) {
        filho->filhos[filho->qtd_chaves + 1]
            = mano->filhos[0];
    }

    for (int i = 0; i < mano->qtd_chaves; ++i) {
        filho->chaves[i + filho->qtd_chaves + 1] = mano->chaves[i];
    }

    if (!filho->eh_folha) {
        for (int i = 0; i <= mano->qtd_chaves; ++i) {
            filho->filhos[i + filho->qtd_chaves + 1]
                = mano->filhos[i];
        }
    }

    for (int i = index + 1; i < nodo->qtd_chaves; ++i) {
        nodo->chaves[i - 1] = nodo->chaves[i];
    }

    for (int i = index + 2; i <= nodo->qtd_chaves; ++i) {
        nodo->filhos[i - 1] = nodo->filhos[i];
    }

    filho->qtd_chaves += mano->qtd_chaves + 1;
    nodo->qtd_chaves--;

    free(mano);
}

void geraArvore(FILE *f, Arvore* arvore){
    (void)f;
    FILE *f_ind = fopen("indice_produto.bin", "rb");
    if(f_ind == NULL){
        printf("Arquivo de indice nao criado!\n");
        return;
    }
    INDICE_PROD leitura;
    while(fread(&leitura, sizeof(leitura), 1, f_ind) == 1)
        insercao(arvore, leitura.chave, leitura.endereco);
    fclose(f_ind);
}

void liberaNodo(NodoArvore* nodo){
    if(nodo == NULL) return;
    if(!nodo->eh_folha){
        int i;
        for(i = 0; i <= nodo->qtd_chaves; i++)
            liberaNodo(nodo->filhos[i]);
    }
    free(nodo->chaves);
    free(nodo->enderecos);
    free(nodo->filhos);
    free(nodo);
}

//refaz a arvore no mesmo objeto, a partir do arquivo de indice
void reconstroiArvore(Arvore* arvore, FILE *f_ind){
    fflush(f_ind);                      //grava no disco antes de geraArvore reabrir o arquivo
    liberaNodo(arvore->raiz);
    arvore->raiz = criaNodo(arvore->grau, true);
    geraArvore(f_ind, arvore);
}

void mostraArvore(NodoArvore* nodo){
	
    if (nodo == NULL)
        return;
    int i;
    for (i = 0; i < nodo->qtd_chaves; i++) {
        if (!nodo->eh_folha) {
            mostraArvore(nodo->filhos[i]);
        }
        printf("chave %d / endereco %d \n", nodo->chaves[i], nodo->enderecos[i]);
    }
    if (!nodo->eh_folha) {
        mostraArvore(nodo->filhos[i]);
    }
}

//----------------BUSCAS DIRETAMENTE NOS ARQUIVOS----------------

//busca todos os eventos de um user
void busca_eventos_usuario_arquivo(FILE *f, long id_user){
    EVENTO evento;
    int cont = 0;
    _fseeki64(f, 0, SEEK_SET);
    while(fread(&evento, sizeof(EVENTO), 1, f) == 1){
        fgetc(f);
        if(!evento.excluido && evento.id_user == id_user){
            escreve_evento(evento);
            cont++;
        }
    }
    printf("\nTotal de eventos do usuario %ld: %d\n", id_user, cont);
}

//conta quantos eventos o user tem
int conta_eventos_usuario_arquivo(FILE *f, long id_user){
    EVENTO evento;
    int cont = 0;
    _fseeki64(f, 0, SEEK_SET);
    while(fread(&evento, sizeof(EVENTO), 1, f) == 1){
        fgetc(f);
        if(!evento.excluido && evento.id_user == id_user) 
			cont++;
    }
    return cont;
}

//mostra primeiros n usuarios no indice
void lista_usuarios_arquivo(FILE *f, long long n){
	EVENTO evento;
	long long mostrados = 0, pos = 0;
	_fseeki64(f, 0, SEEK_SET);
	while(mostrados < n && fread(&evento, sizeof(EVENTO), 1, f) == 1){
		fgetc(f);
		if(!evento.excluido){
			printf("ID usuario %ld | Endereco %lld\n", evento.id_user, pos);
			mostrados++;
		}
		pos += TAM_REG_EVENTO;
	}
}
//************BUSCA INDICES************

void busca_produto(FILE *f, FILE *f_ind, long long procurado, Arvore *arvore){
    _fseeki64(f_ind, 0, SEEK_END);
    long long fim = ftell(f_ind) / TAM_REG_IND_PROD;    //ftell(f) - tamanho em bytes, tamanho de um registro de produto
    fim --;                                     //qtd de produtos - 1 = ultima posicao
	
	long long endereco = 0;
	
	if(arvore!=NULL){
		printf("pesquisando (arvore) \n");
		endereco = pesquisa_arvore(arvore->raiz, procurado);
		printf("endereco encontrado: %d \n", endereco);
	}
	
	else{
		printf("pesquisando (indice) \n");
		endereco = pesquisa_binaria_indice(fim, TAM_REG_IND_PROD, f_ind, 0, procurado);
		printf("endereco encontrado: %d \n", endereco);
	}
		
    if(endereco == -1){
        printf("Entrada nao esta no arquivo ou e invalida (endereco = -1)\n");
        return;
    }
    
    long long restantes = TAM_BLOCO;
    long long ate_fim = QTD_PROD_ARQ - endereco / TAM_REG_PROD;
    if(restantes > ate_fim)
        restantes = ate_fim;
        
    PRODUTO produto, anterior;
    memset(&anterior, 0, sizeof(PRODUTO));      //anterior.prox = 0 caso nada seja lido
    bool achou = false;
    int i;    
    
    _fseeki64(f, endereco, SEEK_SET);

    for(i=0;i<restantes;i++){
    	if(fread(&produto, sizeof(PRODUTO), 1, f) != 1)
    		break;	//fim arquivo
    	fgetc(f);	//consome \n
    	if(produto.id_produto == procurado){
    		achou = true;
			break;	
    	}
    	if(produto.id_produto > procurado)
    		break; //numero e maior que o procurado, procurado nao esta no arquivo
    	anterior = produto;
	}
    while(!achou && anterior.prox != 0){
        _fseeki64(f, anterior.prox, SEEK_SET);
        if(fread(&produto, sizeof(PRODUTO), 1, f) != 1)
            break;
        if(produto.id_produto == procurado){
            achou = true;
            break;
        }
        if(produto.id_produto > procurado)
            break;                              //cadeia e crescente: nao existe
        anterior = produto;
    }

    if(achou && !produto.excluido)
        escreve_produto(produto);
    else
        printf("Entrada nao esta no arquivo ou e invalida (Nao achou/produto excluido) \n ");
}

void busca_evento(FILE *f, FILE *f_ind, long long procurado){
    _fseeki64(f_ind, 0, SEEK_END);                          //corrigido: tamanho do INDICE, nao do arquivo de dados
    long long fim = _ftelli64(f_ind) / TAM_REG_IND_EVENTO;
    fim --;
    long long endereco = pesquisa_binaria_indice(fim, TAM_REG_IND_EVENTO, f_ind, 1, procurado);
    if(endereco == -1){
        printf("Entrada nao esta no arquivo ou e invalida");
        return;
    }

    long long restantes = TAM_BLOCO;
    long long ate_fim = QTD_EVEN_ARQ - endereco / TAM_REG_EVENTO;
    if(restantes > ate_fim)
        restantes = ate_fim;

    EVENTO evento, anterior;
    memset(&anterior, 0, sizeof(EVENTO));
    bool achou = false;
    int i;

    _fseeki64(f, endereco, SEEK_SET);
    
    for(i=0;i<restantes;i++){
        if(fread(&evento, sizeof(EVENTO), 1, f) != 1)
            break;
        fgetc(f);
        if(evento.id_evento == procurado){
            achou = true;
            break;
        }
        if(evento.id_evento > procurado)
            break;
        anterior = evento;
    }

    while(!achou && anterior.prox != 0){
        _fseeki64(f, anterior.prox, SEEK_SET);
        if(fread(&evento, sizeof(EVENTO), 1, f) != 1)
            break;
        if(evento.id_evento == procurado){
            achou = true;
            break;
        }
        if(evento.id_evento > procurado)
            break;
        anterior = evento;
    }

    if(achou && !evento.excluido)
        escreve_evento(evento);
    else
        printf("Entrada nao esta no arquivo ou e invalida");
}


//************INSERCAO************

void completa_com_espacos(char *dest, const char *src, int tamanho) {
    int n = strcspn(src, "\r\n");

    if (n > tamanho - 1)
        n = tamanho - 1;

    memcpy(dest, src, n);
    memset(dest + n, ' ', tamanho - 1 - n);
    dest[tamanho - 1] = '\0';
}

PRODUTO cria_produto(long id_produto, char categoria[50], char marca[21], double preco){
    PRODUTO produto;
    memset(&produto, 0, sizeof(PRODUTO));
    produto.id_produto = id_produto;
    completa_com_espacos(produto.categoria, categoria, 50);
    completa_com_espacos(produto.marca, marca, 21);
    produto.preco = preco;
    produto.excluido = false;
    produto.prox = 0;
    return produto;
}

EVENTO cria_evento(long long id_evento, char id_sessao[37], long id_user, char tipo_sessao[17], char horario[24]){
    EVENTO evento;
    memset(&evento, 0, sizeof(EVENTO));
    evento.id_evento = id_evento;
    completa_com_espacos(evento.id_sessao, id_sessao, 37);
    evento.id_user = id_user;
    completa_com_espacos(evento.tipo_sessao, tipo_sessao, 17);
    completa_com_espacos(evento.horario, horario, 24);
    evento.excluido = false;
    evento.prox = 0;
    return evento;
}

int insercao_arquivo_produtos(FILE *f, FILE *f_ind, PRODUTO novo){
    _fseeki64(f, 0, SEEK_SET);
    PRODUTO primeiro;
    if(fread(&primeiro, sizeof(PRODUTO), 1, f) != 1)
        return 0;   //nao leu

    if(novo.id_produto == primeiro.id_produto){
    	if(!primeiro.excluido)
        	return 0;   //jÃ¡ existe
        novo.prox = primeiro.prox;
        _fseeki64(f, 0, SEEK_SET);
        fwrite(&novo, sizeof(PRODUTO), 1, f);
        return 1;
	}
    if(novo.id_produto < primeiro.id_produto){  //insere no inicio
        //antigo primeiro vai para o fim
        _fseeki64(f, 0, SEEK_END);
        long long posicao = _ftelli64(f);
        fwrite(&primeiro, sizeof(PRODUTO), 1, f);
        fputc('\n', f);
        
        //novo fica na primeira posicao do arquivo
        novo.prox = posicao;
        _fseeki64(f, 0, SEEK_SET);
        fwrite(&novo, sizeof(PRODUTO), 1, f);
        fputc('\n', f);

        //ajusta primeira entrada do indice
        INDICE_PROD ind;
        _fseeki64(f_ind, 0, SEEK_SET);
        if(fread(&ind, sizeof(INDICE_PROD), 1, f_ind) == 1){
            ind.chave = novo.id_produto;
            _fseeki64(f_ind, 0, SEEK_SET);
            fwrite(&ind, sizeof(INDICE_PROD), 1, f_ind); 
        }
        return 1;
    }
    else{ // insere no meio ou fim
        _fseeki64(f_ind, 0, SEEK_END);
        long long fim = _ftelli64(f_ind) / TAM_REG_IND_PROD;
        fim--; //endereco inicial do inserido
        long long endereco = pesquisa_binaria_indice(fim, TAM_REG_IND_PROD, f_ind, 0, novo.id_produto);
        if(endereco == -1)
            return 0;
        //endereco = endereco inicial do bloco
        

        //acha o endereco do registro que apontarÃ¡ para o adicionado (pos_ant)
        long long restantes = TAM_BLOCO;
        long long ate_fim = QTD_PROD_ARQ - endereco / TAM_REG_PROD;   //registros ordenados que faltam
        if(restantes > ate_fim)
            restantes = ate_fim;

        _fseeki64(f, endereco, SEEK_SET);
        int i;
        long long pos = endereco, pos_ant = endereco;
        PRODUTO lido;
        for(i=0;i<restantes;i++){
            if(fread(&lido, sizeof(PRODUTO), 1, f) != 1)
                return 0;   //nao conseguiu ler
            fgetc(f);       //consome \n
            if(lido.id_produto == novo.id_produto){
             	if(!lido.excluido)
                    return 0;   //produto ja existe
                novo.prox = lido.prox;                  //reativa no mesmo lugar
                _fseeki64(f, pos, SEEK_SET);
                fwrite(&novo, sizeof(PRODUTO), 1, f);
                return 1;
            }
            if(lido.id_produto > novo.id_produto)
                break;      //anterior terÃ¡ ele como proximo
            pos_ant = pos;
            pos += TAM_REG_PROD;
        }

        //segue os prox enquanto chave for menor que a do novo
        _fseeki64(f, pos_ant, SEEK_SET);
        PRODUTO anterior;
        if(fread(&anterior, sizeof(PRODUTO), 1, f) != 1)
            return 0;   //nao conseguiu ler
        while(anterior.prox != 0){
            _fseeki64(f, anterior.prox, SEEK_SET);
            if(fread(&lido, sizeof(PRODUTO), 1, f) != 1)
                return 0;
            if(lido.id_produto == novo.id_produto){
                if(!lido.excluido)
                    return 0;   //ja existe
                novo.prox = lido.prox;                  //reativa no mesmo lugar
                _fseeki64(f, anterior.prox, SEEK_SET);
                fwrite(&novo, sizeof(PRODUTO), 1, f);
                return 1;
            }
            if(lido.id_produto > novo.id_produto)
                break;
            pos_ant = anterior.prox;
            anterior = lido;
        }

        //grava novo no fim (herdando prox do seu anterior)
        novo.prox = anterior.prox;
        _fseeki64(f, 0, SEEK_END);
        long long pos_novo = _ftelli64(f);
        fwrite(&novo, sizeof(PRODUTO), 1, f);
        fputc('\n', f);

        //anterior passa a apontar para ele
        anterior.prox = pos_novo;
        _fseeki64(f, pos_ant, SEEK_SET);
        fwrite(&anterior, sizeof(PRODUTO), 1, f);
        return 1;
    }
}

int insercao_arquivo_eventos(FILE *f, FILE *f_ind, EVENTO novo, NODO_LISTA **tabela_hash){
    _fseeki64(f, 0, SEEK_SET);
    EVENTO primeiro;
    if(fread(&primeiro, sizeof(EVENTO), 1, f) != 1)
        return 0;   //nao leu
	
	//mesmo id que primeiro registro
    if(novo.id_evento == primeiro.id_evento){
    	if(!primeiro.excluido)
        	return 0;   //jÃ¡ existe
        novo.prox = primeiro.prox;
        _fseeki64(f, 0, SEEK_SET);
        fwrite(&novo, sizeof(EVENTO), 1, f);
        adiciona_na_lista(novo.id_user, 0, tabela_hash);
        return 1;
	}
	//id menor que id do primeiro registro
    if(novo.id_evento < primeiro.id_evento){  //insere no inicio
        //antigo primeiro vai para o fim
        _fseeki64(f, 0, SEEK_END);
        long long posicao = _ftelli64(f);
        fwrite(&primeiro, sizeof(EVENTO), 1, f);
        fputc('\n', f);
        
        //novo fica na primeira posicao do arquivo
        novo.prox = posicao;
        _fseeki64(f, 0, SEEK_SET);
        fwrite(&novo, sizeof(EVENTO), 1, f);
        fputc('\n', f);	
		if(!primeiro.excluido)
    		atualiza_endereco_indice(primeiro.id_user, 0, posicao, tabela_hash);
		adiciona_na_lista(novo.id_user, 0, tabela_hash);
		
        //ajusta primeira entrada do indice
        INDICE_EVENTO ind;
        _fseeki64(f_ind, 0, SEEK_SET);
        if(fread(&ind, sizeof(INDICE_EVENTO), 1, f_ind) == 1){
            ind.chave = novo.id_evento;
            _fseeki64(f_ind, 0, SEEK_SET);
            fwrite(&ind, sizeof(INDICE_EVENTO), 1, f_ind); 
        }
        return 1;
    }
    else{ // insere no meio ou fim
        _fseeki64(f_ind, 0, SEEK_END);
        long long fim = _ftelli64(f_ind) / TAM_REG_IND_EVENTO;
        fim--; //endereco inicial do inserido
        long long endereco = pesquisa_binaria_indice(fim, TAM_REG_IND_EVENTO, f_ind, 1, novo.id_evento);
        if(endereco == -1)
            return 0;
        //endereco = endereco inicial do bloco
        

        //acha o endereco do registro que apontarÃ¡ para o adicionado (pos_ant)
        long long restantes = TAM_BLOCO;
        long long ate_fim = QTD_EVEN_ARQ - endereco / TAM_REG_EVENTO;   //registros ordenados que faltam
        if(restantes > ate_fim)
            restantes = ate_fim;

        _fseeki64(f, endereco, SEEK_SET);
        int i;
        long long pos = endereco, pos_ant = endereco;
        EVENTO lido;
        for(i=0;i<restantes;i++){
            if(fread(&lido, sizeof(EVENTO), 1, f) != 1)
                return 0;   //nao conseguiu ler
            fgetc(f);       //consome \n
            if(lido.id_evento == novo.id_evento){
             	if(!lido.excluido)
                    return 0;   //produto ja existe
                novo.prox = lido.prox;                  //reativa no mesmo lugar
 				_fseeki64(f, pos, SEEK_SET);
            	fwrite(&novo, sizeof(EVENTO), 1, f);
           		adiciona_na_lista(novo.id_user, pos, tabela_hash);
            	return 1;
            }
            if(lido.id_evento > novo.id_evento)
                break;      //anterior terÃ¡ ele como proximo
            pos_ant = pos;
            pos += TAM_REG_EVENTO;
        }

        //segue os prox enquanto chave for menor que a do novo
        _fseeki64(f, pos_ant, SEEK_SET);
        EVENTO anterior;
        if(fread(&anterior, sizeof(EVENTO), 1, f) != 1)
            return 0;   //nao conseguiu ler
        while(anterior.prox != 0){
            _fseeki64(f, anterior.prox, SEEK_SET);
            if(fread(&lido, sizeof(EVENTO), 1, f) != 1)
                return 0;
            if(lido.id_evento == novo.id_evento){
                if(!lido.excluido)
                    return 0;   //ja existe
                novo.prox = lido.prox;                  //reativa no mesmo lugar
                long long end_reativado = anterior.prox;
				_fseeki64(f, end_reativado, SEEK_SET);
                fwrite(&novo, sizeof(EVENTO), 1, f);
				adiciona_na_lista(novo.id_user, end_reativado, tabela_hash);              
                return 1;
            }
            if(lido.id_evento > novo.id_evento)
                break;
            pos_ant = anterior.prox;
            anterior = lido;
        }

        //grava novo no fim (herdando prox do seu anterior)
        novo.prox = anterior.prox;
        _fseeki64(f, 0, SEEK_END);
        long long pos_novo = _ftelli64(f);
        fwrite(&novo, sizeof(EVENTO), 1, f);
        fputc('\n', f);
		adiciona_na_lista(novo.id_user, pos_novo, tabela_hash);
        //anterior passa a apontar para ele
        anterior.prox = pos_novo;
        _fseeki64(f, pos_ant, SEEK_SET);
        fwrite(&anterior, sizeof(EVENTO), 1, f);
        return 1;
    }
}

//************REMOCAO************

int remocao_arquivo_produtos(FILE *f, FILE *f_ind, long long procurado){
	//achar bloco com pesquisa binaria no indice
	_fseeki64(f_ind, 0, SEEK_END);
    long long fim = _ftelli64(f_ind) / TAM_REG_IND_PROD;
    fim--;
    long long endereco = pesquisa_binaria_indice(fim, TAM_REG_IND_PROD, f_ind, 0, procurado);
    //'endereco' tem o endereco inicial do bloco
	
	if(endereco == -1)
        return 0;       //menor que a primeira chave: nao existe
   
    //limita quantidade de registros lidos (o ultimo bloco pode ser menor que TAM_BLOCO)
    long long restantes = TAM_BLOCO;
    long long ate_fim = QTD_PROD_ARQ - (endereco / TAM_REG_PROD); // qtd de produtos do arquivo - posicao do primeiro registro do bloco = qtd de registros na parte ordenada do bloco
    if(restantes > ate_fim)
        restantes = ate_fim;

    PRODUTO produto, anterior;
    memset(&anterior, 0, sizeof(PRODUTO));
    long long posicao = endereco, pos_achou = -1;
    int i;

    //ler parte ordenada
    _fseeki64(f, endereco, SEEK_SET);
    for(i=0;i<restantes;i++){
        if(fread(&produto, sizeof(PRODUTO), 1, f) != 1)
            break;		//nao conseguiu ler
        fgetc(f);       //consome \n
        if(produto.id_produto == procurado){ //achou
            pos_achou = posicao; 
            break;
        }
        if(produto.id_produto > procurado) //chave nÃ£o encontrada
            break;
        //menor - avanca
        anterior = produto;
        posicao += TAM_REG_PROD;
    }

    //parte fora da ordenacao (prox)
    while(pos_achou == -1 && anterior.prox != 0){
        posicao = anterior.prox;
        _fseeki64(f, posicao, SEEK_SET);
        if(fread(&produto, sizeof(PRODUTO), 1, f) != 1)
            break;
        if(produto.id_produto == procurado){
            pos_achou = posicao;
            break;
        }
        if(produto.id_produto > procurado)
            break;
        anterior = produto;
    }

    if(pos_achou == -1 || produto.excluido)
        return 0;

    //regrava o registro com excluido = true 
    produto.excluido = true;
    _fseeki64(f, pos_achou, SEEK_SET);
    fwrite(&produto, sizeof(PRODUTO), 1, f);
    fflush(f);
    return 1;
}

int remocao_arquivo_eventos(FILE *f, FILE *f_ind, long long procurado, NODO_LISTA **tabela_hash){
	//achar bloco com pesquisa binaria no indice
	_fseeki64(f_ind, 0, SEEK_END);
    long long fim = _ftelli64(f_ind) / TAM_REG_IND_EVENTO;
    fim--;
    long long endereco = pesquisa_binaria_indice(fim, TAM_REG_IND_EVENTO, f_ind, 1, procurado);
    //'endereco' tem o endereco inicial do bloco
	
	if(endereco == -1)
        return 0;       //menor que a primeira chave: nao existe
   
    //limita quantidade de registros lidos (o ultimo bloco pode ser menor que TAM_BLOCO)
    long long restantes = TAM_BLOCO;
    long long ate_fim = QTD_EVEN_ARQ - (endereco / TAM_REG_EVENTO); // qtd de produtos do arquivo - posicao do primeiro registro do bloco = qtd de registros na parte ordenada do bloco
    if(restantes > ate_fim)
        restantes = ate_fim;

    EVENTO evento, anterior;
    memset(&anterior, 0, sizeof(EVENTO));
    long long posicao = endereco, pos_achou = -1;
    int i;

    //ler parte ordenada
    _fseeki64(f, endereco, SEEK_SET);
    for(i=0;i<restantes;i++){
        if(fread(&evento, sizeof(EVENTO), 1, f) != 1)
            break;		//nao conseguiu ler
        fgetc(f);       //consome \n
        if(evento.id_evento == procurado){ //achou
            pos_achou = posicao; 
            break;
        }
        if(evento.id_evento > procurado) //chave nÃ£o encontrada
            break;
        //menor - avanca
        anterior = evento;
        posicao += TAM_REG_EVENTO;
    }

    //parte fora da ordenacao (prox)
    while(pos_achou == -1 && anterior.prox != 0){
        posicao = anterior.prox;
        _fseeki64(f, posicao, SEEK_SET);
        if(fread(&evento, sizeof(EVENTO), 1, f) != 1)
            break;
        if(evento.id_evento == procurado){
            pos_achou = posicao;
            break;
        }
        if(evento.id_evento > procurado)
            break;
        anterior = evento;
    }

    if(pos_achou == -1 || evento.excluido)
        return 0;

    //regrava o registro com excluido = true 
    evento.excluido = true;
    _fseeki64(f, pos_achou, SEEK_SET);
    fwrite(&evento, sizeof(EVENTO), 1, f);
    fflush(f);
    remove_nodo_indice(evento.id_user, pos_achou, tabela_hash);
    return 1;
}

//************ PESQUISAS ************

void pesquisa_sequencial_arquivo_produtos(FILE *f, long long qtd_desejada){
	if(f == NULL || qtd_desejada <= 0){
		printf("Busca invalida!\n");
		return;	
	}
	
	PRODUTO produto;
	long long posicao_arq, posicao_prox, cont = 0;
	long long i;
	_fseeki64(f, 0, SEEK_SET);
	for(i=0; i<QTD_PROD_ARQ && cont < qtd_desejada; i++){
		if(fread(&produto, sizeof(PRODUTO), 1, f) == 1){
			fgetc(f);
			if(!produto.excluido){
				escreve_produto(produto);
				cont++;	
			}
			if(produto.prox != 0){
				posicao_arq = _ftelli64(f); // posicao atual do arquivo
				posicao_prox = produto.prox;
				while(posicao_prox != 0 && cont < qtd_desejada){
					_fseeki64(f, posicao_prox, SEEK_SET);
					if (fread(&produto, sizeof(PRODUTO), 1, f) != 1)
           		 		 break;
           		 	if(!produto.excluido){
            			escreve_produto(produto);
            			cont++;	
            		}
					posicao_prox = produto.prox;
				}	
				_fseeki64(f, posicao_arq, SEEK_SET);
			}
		}
	}
}
void pesquisa_sequencial_arquivo_eventos(FILE *f, long long qtd_desejada){
	if(f == NULL || qtd_desejada <= 0){
		printf("Busca invalida!\n");
		return;	
	}
	
	EVENTO evento;
	long long posicao_arq, posicao_prox, cont = 0;
	long long i;
	_fseeki64(f, 0, SEEK_SET);
	for(i=0; i < QTD_EVEN_ARQ && cont < qtd_desejada; i++){
		if(fread(&evento, sizeof(EVENTO), 1, f) == 1){
			fgetc(f);
			if(!evento.excluido){
				escreve_evento(evento);	
				cont++;
			}
			if(evento.prox != 0){
				posicao_arq = _ftelli64(f); // posicao atual do arquivo
				posicao_prox = evento.prox;
				while(posicao_prox != 0 && cont < qtd_desejada){
					_fseeki64(f, posicao_prox, SEEK_SET);
					if (fread(&evento, sizeof(EVENTO), 1, f) != 1)
           		 		 break;
           		 	if(!evento.excluido){
            			escreve_evento(evento);
            			cont++;	
            		}
					posicao_prox = evento.prox;
				}	
				_fseeki64(f, posicao_arq, SEEK_SET);
			}
		}
	}
}

void pesquisa_binaria_arquivo_produtos(FILE *f, long procurado){
	long long endereco = pesquisa_binaria_arquivo(QTD_PROD_ARQ - 1, TAM_REG_PROD, f, 0, procurado);
	if(endereco == -1){
		printf("Produto nao encontrado!\n");
		return;	
	}
	PRODUTO produto;

    _fseeki64(f, endereco, SEEK_SET);

    if (fread(&produto, sizeof(PRODUTO), 1, f) == 1) {
        if(!produto.excluido)
            escreve_produto(produto);
        else
            printf("Produto excluido!\n");
    }else 
        printf("Erro ao ler produto!\n");
    
}

void pesquisa_binaria_arquivo_eventos(FILE *f, long long procurado){	
	long long endereco = pesquisa_binaria_arquivo(QTD_EVEN_ARQ - 1, TAM_REG_EVENTO, f, 1, procurado);
    if (endereco == -1) {
        printf("Evento nao encontrado!\n");
        return;
    }
    EVENTO evento;

    _fseeki64(f, endereco, SEEK_SET);

    if(fread(&evento, sizeof(EVENTO), 1, f) == 1) {
        if(!evento.excluido)
            escreve_evento(evento);
        else
            printf("Evento excluido!\n");
    }else
        printf("Erro ao ler evento!\n");
}

long long quantidade_registros_produto(FILE *f) {
    if (_fseeki64(f, 0, SEEK_END) != 0)
        return -1;
    long long tamanho = _ftelli64(f);
    if (tamanho < 0 || tamanho % TAM_REG_PROD != 0)
        return -1;
        
    return tamanho / TAM_REG_PROD;
}

void produto_mais_caro(FILE *f){
	long long quantidade = quantidade_registros_produto(f);

    if (quantidade < 0) {
        printf("Erro ao ler o arquivo de produtos.\n");
        return;
    }	
    
    PRODUTO mais_caro;
    bool encontrado = false;
	long long i;
    for (i = 0; i < quantidade; i++){
        long long endereco = i * TAM_REG_PROD;
        if (_fseeki64(f, endereco, SEEK_SET) != 0) {
            printf("Erro ao acessar o arquivo.\n");
            return;
        }
        PRODUTO produto;
        if (fread(&produto, sizeof(PRODUTO), 1, f) != 1) {
            printf("Erro ao ler um produto.\n");
            return;
        }

        if (!produto.excluido && (!encontrado || produto.preco > mais_caro.preco)) {
            mais_caro = produto;
            encontrado = true;
        }
    }

    if (!encontrado) {
        printf("Nenhum produto encontrado.\n");
        return;
    }

    printf("\nProduto com maior preco:\n");
    escreve_produto(mais_caro);
}

void consulta_produtos_categoria(FILE *f){
    if (f == NULL) {
        printf("Arquivo de produtos invalido!\n");
        return;
    }

    char categoria[50];
    char categoria_busca[50];
	while (getchar() != '\n'); //limpa buffer
    printf("Digite a categoria: ");
    fgets(categoria, sizeof(categoria), stdin);
    categoria[strcspn(categoria, "\r\n")] = '\0';
    completa_com_espacos(categoria_busca, categoria, 50);

    PRODUTO produto;
    long long i;
    int encontrados = 0;

    _fseeki64(f, 0, SEEK_SET);

    for (i = 0; i < QTD_PROD_ARQ; i++) {
        if (fread(&produto, sizeof(PRODUTO), 1, f) != 1) 
            break;
        fgetc(f); // Consome o '\n' do registro

        if (!produto.excluido && strcmp(produto.categoria, categoria_busca) == 0){
            escreve_produto(produto);
            encontrados++;
        }
    }
    if (encontrados == 0)
        printf("Nenhum produto ativo encontrado nessa categoria.\n");
    else
        printf("\nTotal de produtos encontrados: %d\n", encontrados);
}

//************ RECONSTRUCAO DE INDICE ************
//nao usada pq o indice nao muda! (Somente sobre parte fixa)
void reconstruir_indice(FILE *f, FILE **f_ind, char *f_nome, int tipo){
    fflush(f);
    fclose(*f_ind);
    if(tipo == 0)
    	cria_indice_prod(f);
    else if(tipo == 1)
    	cria_indice_evento(f);
    *f_ind = fopen(f_nome, "r+b");
    if(*f_ind == NULL)
        printf("Nao foi possivel reabrir o arquivo de indice!\n");
    else
        printf("Indice reconstruido (somente parte ordenada).\n");
}

//************ COMPRESSAO ************
//apenas sequencias com 3 ou mais bytes são comprimidas
int comprime_rle(FILE *f_entrada){
    FILE *f_saida = fopen("arq_comprimido.bin", "wb");
    if(!f_saida){
        printf("Nao foi possivel abrir o arquivo!\n");
        return 1;
    }
    _fseeki64(f_entrada, 0, SEEK_SET);

    unsigned char lit[127];     // literais pendentes
    int nlit = 0;               //quantidade de bytes em lit[127]
    int atual = fgetc(f_entrada);
    if(atual == EOF){ 
        fclose(f_saida); 
        return 1; 
    }

    while(atual != EOF){
        // conta repeticoes do byte atual (maximo 127)
        int rep = 1, prox;
        while((prox = fgetc(f_entrada)) == atual && rep < 127)
            rep++; //prox == atual -> repeticao

        if(rep >= 3){
            if(nlit > 0){                       // verifica se ha literais pendentes
                fputc(nlit, f_saida);
                fwrite(lit, 1, nlit, f_saida);  //grava bytes armazenados no vetor
                nlit = 0; //limpa vet logicamente
            }
            //grava sequencia comprimida (cabeçalho e byte)
            fputc(0x80 | rep, f_saida);
            fputc(atual, f_saida);
        }else{  //armazena literais
            int i;
            for(i = 0; i < rep; i++){           // 1 ou 2 bytes: vao como literais
                lit[nlit++] = (unsigned char)atual;
                if(nlit == 127){
                    fputc(nlit, f_saida);
                    fwrite(lit, 1, nlit, f_saida);
                    nlit = 0;
                }
            }
        }
        atual = prox; //prox byte
    }
    if(nlit > 0){ //grava literais que não foram escritos
        fputc(nlit, f_saida);
        fwrite(lit, 1, nlit, f_saida);
    }
    fclose(f_saida);
    return 0;
}

int descomprime_rle(const char *nome_comprimido, const char *nome_saida){
    FILE *entrada = fopen(nome_comprimido, "rb");
    if(entrada == NULL){
        printf("Nao foi possivel abrir o arquivo comprimido!\n");
        return 1;
    }
    FILE *saida = fopen(nome_saida, "wb");
    if(saida == NULL){
        printf("Nao foi possivel criar o arquivo de saida!\n");
        fclose(entrada);
        return 1;
    }

    int cab;
    while((cab = fgetc(entrada)) != EOF){
        int n = cab & 0x7F, i;
        if(cab & 0x80){                         // sequencia
            int valor = fgetc(entrada);
            if(valor == EOF) break;
            for(i = 0; i < n; i++) fputc(valor, saida);
        }else{                                  // literais
            for(i = 0; i < n; i++){
                int b = fgetc(entrada);
                if(b == EOF) break;
                fputc(b, saida);
            }
        }
    }
    fclose(entrada);
    fclose(saida);
    return 0;
}

//************ MENUS ************

void menu_produtos(FILE *f, FILE *f_ind, Arvore *arvore){
    int escolha;
    clock_t t;
    do {
        printf("\nArquivo de Produtos\n");
        printf("1) Pesquisa por indice\n");
        printf("2) Pesquisa com arvore B\n");
        printf("3) Pesquisa binaria direto no arquivo\n");
        printf("4) Mostrar produtos\n");
        printf("5) Excluir produto\n");
        printf("6) Adicionar Produto\n");
        printf("7) Mostrar produto mais caro\n");
        printf("8) Mostrar produtos de uma categoria\n");

        printf("0) Voltar\n");
        scanf("%d", &escolha);
        
        switch(escolha){
            case 1: {
            	system("cls");
            	long procurado;
                printf("\nPesquisa por Indice\n");
                printf("ID procurado: \n");
                scanf("%ld", &procurado);
                
                t = clock();
				busca_produto(f, f_ind, procurado, NULL);
				t = clock() - t;
				double tempo = ((double)t)/CLOCKS_PER_SEC;
				printf("Pesquisa realizada em %f segundos!\n\n", tempo);
				
                break;
            }
            
            case 2: {
            	system("cls");
            	long procurado;
                printf("\nPesquisa com árvore B\n");
                printf("ID procurado: \n");
                scanf("%ld", &procurado);
                
				t = clock();
				busca_produto(f, f_ind, procurado, arvore);
				t = clock() - t;
				double tempo = ((double)t)/CLOCKS_PER_SEC;
				printf("Pesquisa realizada em %f segundos!\n\n", tempo);
                
                break;
            }
            
            case 3: {
            	system("cls");
            	long procurado;
                printf("\nPesquisa Binaria direto no arquivo\n");
                printf("ID procurado: \n");
                scanf("%ld", &procurado);
                pesquisa_binaria_arquivo_produtos(f, procurado);    
                break;
            }
            case 4: {
            	system("cls");
            	long qtd;
                printf("\nMostrar produtos\n");
                printf("Mostrar quantos?");
                scanf("%ld", &qtd);
                pesquisa_sequencial_arquivo_produtos(f, qtd);
                break;
            }
            case 5: {
            	system("cls");
            	long long procurado;
                printf("\nExcluir produto\n");
                printf("Id do registro a excluir: ");
                scanf("%lld", &procurado);
                remocao_arquivo_produtos(f, f_ind, procurado);
                break;
            }
            case 6: {
            	system("cls");
            	long id_produto;
            	char categoria[50], marca[21];
            	double preco;
            	
                printf("\nAdicionar Produto\n");
                printf("Id produto: ");
                scanf("%ld", &id_produto);
                while (getchar() != '\n'); //limpa buffer
                printf("Categoria: ");
                fgets(categoria, sizeof(categoria), stdin);
                categoria[strcspn(categoria, "\r\n")] = '\0';
                printf("Marca: ");
                fgets(marca, sizeof(marca), stdin);
                marca[strcspn(marca, "\r\n")] = '\0';
                printf("Preco: ");
                scanf("%lf", &preco);
            	
				PRODUTO novo = cria_produto(id_produto, categoria, marca, preco);
                insercao_arquivo_produtos(f, f_ind, novo);
                insercao_arquivo_produtos(f, f_ind, novo);
				reconstroiArvore(arvore, f_ind);
                
                break;
            }
            case 7: {
            	system("cls");
            	printf("\nMostrar mais caro:\n");	
            	produto_mais_caro(f);
            	break;
            }
            case 8: {
            	system("cls");
            	printf("\nMostrar produtos de uma categoria:\n");	
            	consulta_produtos_categoria(f);
            	break;
            }
            case 0:     
            	system("cls");
                printf("\nVoltando ao menu principal...\n");
                break; 
            default:
            	system("cls");
                printf("\n! Entrada Invalida !\n");
                break;
        }
    }while(escolha !=0); 
}

void menu_eventos(FILE *f, FILE *f_ind, NODO_LISTA **tabela_hash){
    int escolha;
    do {
        printf("1) Pesquisa por indice\n");
        printf("2) Pesquisa binaria direto no arquivo\n");
        printf("3) Mostrar eventos\n");
        printf("4) Excluir evento\n");
        printf("5) Adicionar evento\n");
//pesquisas indice hash
		printf("-Pesquisas hash\n");
        printf("6) Buscar eventos de um usuario\n");
        printf("7) Contar eventos de um usuario\n");
        printf("8) Listar usuarios\n");
        printf("-Pesquisas arquivo\n");
        printf("9) Buscar eventos de um usuario\n");
        printf("10) Contar eventos de um usuario\n");
        printf("11) Listar usuarios\n");
        printf("0) Voltar\n");
        scanf("%d", &escolha);
        
        switch(escolha){
            case 1: {
                system("cls");
            	long long procurado;
                printf("\nPesquisa por Indice\n");
                printf("ID procurado:");
                scanf("%lld", &procurado);
                busca_evento(f, f_ind, procurado);
                break;
            }
            case 2: {
            	system("cls");
            	long long procurado;
                printf("\nPesquisa Binaria direto no arquivo\n");
                printf("ID procurado:");
                scanf("%lld", &procurado);
                pesquisa_binaria_arquivo_eventos(f, procurado);    
                break;
            }
            case 3: {
            	system("cls");
                long long qtd;
                printf("\nMostrar eventos\n");
                printf("Mostrar quantos?");
                scanf("%lld", &qtd);
                pesquisa_sequencial_arquivo_eventos(f, qtd);
                break;
            }
            case 4:{
            	system("cls");
            	long long procurado;
                printf("\nExcluir evento\n");
                printf("Id do registro a excluir: ");
                scanf("%lld", &procurado);
                remocao_arquivo_eventos(f, f_ind, procurado, tabela_hash);
				break;
            }
            case 5: {
            	system("cls");
            	long long id_evento;
            	long id_user;
            	char id_sessao[37], tipo_sessao[17], horario[24];
            	
                printf("\nAdicionar evento\n");
                printf("ID evento: ");
                scanf("%lld", &id_evento);
                printf("ID user: ");
                scanf("%ld", &id_user);
                while (getchar() != '\n'); //limpa buffer
                printf("ID sessao: ");
                fgets(id_sessao, sizeof(id_sessao), stdin);
                id_sessao[strcspn(id_sessao, "\r\n")] = '\0';
                printf("Tipo sessao: ");
                fgets(tipo_sessao, sizeof(tipo_sessao), stdin);
                tipo_sessao[strcspn(tipo_sessao, "\r\n")] = '\0';
                printf("Horario: ");
                fgets(horario, sizeof(horario), stdin);
    			horario[strcspn(horario, "\r\n")] = '\0';
            	
				EVENTO novo = cria_evento(id_evento, id_sessao, id_user, tipo_sessao, horario);
                insercao_arquivo_eventos(f, f_ind, novo, tabela_hash);
                break;
            }
            case 6: {
            	system("cls");
			    long id_user;
			    printf("ID do usuario: ");
			    scanf("%ld", &id_user);
			    busca_eventos_usuario(f, tabela_hash, id_user);
			    break;
			}
			case 7: {
				system("cls");
			    long id_user;
			    printf("ID do usuario: ");
			    scanf("%ld", &id_user);
			    printf("Eventos: %d\n", conta_eventos_usuario(tabela_hash, id_user));
			    break;
			}
			case 8: {
				system("cls");
			    long long n;
			    printf("Quantos listar? ");
			    scanf("%lld", &n);
			    lista_usuarios_hash(tabela_hash, n);
			    break;
			}
			case 9: {
				system("cls");
			    long id_user;
			    printf("ID do usuario: ");
			    scanf("%ld", &id_user);
			    busca_eventos_usuario_arquivo(f, id_user);
			    break;
			}
			case 10: {
				system("cls");
			    long id_user;
			    printf("ID do usuario: ");
			    scanf("%ld", &id_user);
			    printf("Eventos: %d\n", conta_eventos_usuario_arquivo(f, id_user));
			    break;
			}
			case 11: {
				system("cls");
			    long long n;
			    printf("Quantos listar: ");
			    scanf("%lld", &n);
			    lista_usuarios_arquivo(f, n);
			    break;
			}
            case 0:
				system("cls");     
                printf("\nVoltando ao menu principal...\n");
                break; 
            default:
                system("cls");
				printf("\n! Entrada Invalida !\n");
                break;
        }
    }while(escolha !=0); 
}

long long tamanho_arquivo(const char *nome){
    FILE *g = fopen(nome, "rb");
    if(g == NULL) return -1;
    _fseeki64(g, 0, SEEK_END);
    long long t = _ftelli64(g);
    fclose(g);
    return t;
}

int main(){
    FILE *f_prod = fopen("produtos.bin", "r+b");
    if(f_prod == NULL){
        printf("Nao foi possivel abrir o arquivo!\n");
        return 1;
	}
    FILE *f_evento = fopen("eventos.bin", "r+b");
        if(f_evento == NULL){
        printf("Nao foi possivel abrir o arquivo!\n");
        return 1;
    }
     
    FILE *f_ind_prod = fopen("indice_produto.bin", "r+b");
    if(f_ind_prod == NULL){
        cria_indice_prod(f_prod);
        f_ind_prod = fopen("indice_produto.bin", "r+b");
    }
    FILE *f_ind_evento = fopen("indice_evento.bin", "r+b");
    if(f_ind_evento == NULL){
        cria_indice_evento(f_evento);       
        f_ind_evento = fopen("indice_evento.bin", "r+b");
    }
    if(f_ind_prod == NULL || f_ind_evento == NULL){
        printf("Nao foi possivel abrir o arquivo de indice!\n");
        return 1;
    }


//cria vetor de posicoes do hash
	NODO_LISTA **tabela_hash = calloc(TAM_HASH, sizeof(NODO_LISTA *));
	if(tabela_hash == NULL){
		printf("Sem memoria!\n"); 
		return 1;
	}
	printf("Construindo indice hash...\n");
	clock_t ini = clock();
	cria_indice_hash_evento(tabela_hash, f_evento);
	printf("Tempo de construcao: %.1f s\n", (double)(clock() - ini) / CLOCKS_PER_SEC);
	

//cria árvore B
	printf("Construindo indice arvore...\n");
	Arvore* arvore = criaArvore(GRAU_ARV);
	clock_t ini2 = clock();
	geraArvore(f_ind_prod, arvore);
	printf("Tempo de construcao: %.1f s\n", (double)(clock() - ini2) / CLOCKS_PER_SEC);
	
	int escolha;    
    do {
        printf("E-commerce \n");
        printf("1) Arquivo de Produtos \n");
        printf("2) Arquivo de Eventos \n"); 
        printf("3) Comprimir eventos (RLE) \n");
		printf("4) Descomprimir (RLE) \n");
        printf("0) Encerrar programa \n");
        scanf("%d", &escolha);
        
        switch (escolha){
            case 1:
            	system("cls");
                printf("\nArquivo de Produtos\n");
                menu_produtos(f_prod, f_ind_prod, arvore);
                break;
            case 2:
            	system("cls");
                printf("\nArquivo de Eventos\n");
                menu_eventos(f_evento, f_ind_evento, tabela_hash);
                break;
            case 3: {
            	system("cls");
			    fflush(f_evento); //inserções e remoções feitas na execucao atual serão gravadas
			    long long antes = tamanho_arquivo("eventos.bin");
			    clock_t ini = clock();
			    if(comprime_rle(f_evento) == 0){
			        long long depois = tamanho_arquivo("arq_comprimido.bin");
			        printf("Original: %lld bytes | Comprimido: %lld bytes | Melhora: %.2f%%\n", antes, depois, 100 - (100.0 * depois / antes));
			        printf("Tempo: %.1f s\n", (double)(clock() - ini) / CLOCKS_PER_SEC);
			    }
			    break;
			}
			case 4: {
				system("cls");
			    clock_t ini = clock();
			    if(descomprime_rle("arq_comprimido.bin", "eventos_descomp.bin") == 0)
			        printf("Descomprimido em eventos_descomp.bin (%.1f s)\n", (double)(clock() - ini) / CLOCKS_PER_SEC);
			    break;
			}
            case 0:
            	system("cls");
                printf("\nencerrando programa...\n");
                break;     
            default:
            	system("cls");
                printf("\n! Entrada Invalida ! \n");
                break;
        }
    }while (escolha !=0);
	
    fclose(f_prod);
    fclose(f_evento);
    fclose(f_ind_prod);
    fclose(f_ind_evento);
    
    return 0;
}
