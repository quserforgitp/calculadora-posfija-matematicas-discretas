/*
  Archivo:    calculadora.c
  Proyecto:   Calculadora de expresiones aritméticas en notación posfija
  Materia:    Matemáticas Discretas - Facultad de Ingeniería Eléctrica, UMSNH
  Profesora:  Dra. Violeta Medina Ríos
  Autores:    Helios Barrera Hernández
              Sebastián Vargas Mosqueda
              Edson Alejandro Sáyago Morales
  Fecha:      13 de diciembre de 2026
---------------------------------------------------------------------------
  Descripción:
      Lee expresiones aritméticas en notación infija (con enteros, decimales,
      operadores +, -, *, / y paréntesis), separa cada expresión en tokens,
      la convierte a notación posfija mediante una pila de operadores con
      arreglos, construye el árbol binario de expresión con memoria dinámica
      (struct y malloc), muestra los recorridos inorden (con los paréntesis
      estrictamente necesarios) y postorden junto con un dibujo del árbol, y
      evalúa la expresión posfija usando una pila de números desplegando su
      estado paso a paso. Al finalizar cada expresión libera el árbol con free.

  Formato de entrada:
      Una expresión aritmética por línea desde la entrada estándar.
      Una línea vacía o la palabra "salir" finaliza el programa.

  Compilación y uso:
      gcc -std=c99 -Wall -Wextra -o calculadora calculadora.c
      ./calculadora
*/

// =========================================================================
// EJEMPLO GUÍA PARA TODO EL ARCHIVO:
// Suponiendo que el usuario ingresa:
//   (2 + 3) * (10 - 8 / 4)
//
// Flujo completo paso a paso:
//   1) Tokenizar:  [ '(' , 2 , '+' , 3 , ')' , '*' , '(' , 10 , '-' , 8 , '/' , 4 , ')' ]
//   2) Posfija:    2 3 + 10 8 4 / - *
//   3) Árbol:      raíz '*' con subárbol izq (+ 2 3) y subárbol der (- 10 (/ 8 4))
//   4) Recorridos: Inorden   -> (2 + 3) * (10 - 8 / 4)
//                  Postorden -> 2 3 + 10 8 4 / - *
//   5) Evaluación: [2] -> [2, 3] -> [5] -> [5, 10] -> [5, 10, 8] -> [5, 10, 8, 4]
//                  -> [5, 10, 2] -> [5, 8] -> [40]  =>  Resultado: 40
// =========================================================================

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_LINEA 1024  // Tamaño máximo de una línea leída desde teclado/archivo
#define MAX_TOKENS 256     // Capacidad máxima de tokens por expresión y tamaño de las pilas
#define EPSILON_CERO 1e-12 // Umbral para evitar imprimir "-0" por precisión flotante

// -------------------- ESTRUCTURAS DE DATOS --------------------

typedef enum TipoToken
{
    TOKEN_NUMERO,    // Ej: 2, 10, 3.5
    TOKEN_OPERADOR,  // Ej: '+', '-', '*', '/'
    TOKEN_PAREN_IZQ, // '('
    TOKEN_PAREN_DER  // ')'
} TipoToken;

typedef struct Token
{
    TipoToken tipo; // Indica si el token guarda un número, operador o paréntesis
    double valor;   // Valor numérico (solo se usa cuando tipo == TOKEN_NUMERO)
    char simbolo;   // Carácter del operador o paréntesis (cuando no es número)
} Token;

typedef struct ListaTokens // FIFO
{
    Token datos[MAX_TOKENS]; // Arreglo secuencial de tokens. Ej: [ '(', 2, '+', ... ]
    int cantidad;            // Número actual de tokens almacenados. Ej: 13 en infija, 9 en posfija
} ListaTokens;

typedef struct PilaOperadores // LIFO
{
    Token datos[MAX_TOKENS]; // Pila con arreglo para operadores y '(' durante la conversión
    int tope;                // Índice del último elemento apilado (-1 si está vacía)
} PilaOperadores;

typedef struct NodoArbol
{
    Token token;                 // Dato del nodo: número (hoja) u operador (nodo interno)
    struct NodoArbol *izquierdo; // Apuntador al subárbol izquierdo (primer operando)
    struct NodoArbol *derecho;   // Apuntador al subárbol derecho (segundo operando)
} NodoArbol;

typedef struct PilaNodos
{
    NodoArbol *datos[MAX_TOKENS]; // Pila con arreglo de apuntadores a subárboles
    int tope;                     // Índice del tope (-1 si está vacía)
} PilaNodos;

typedef struct PilaNumeros //
{
    double datos[MAX_TOKENS]; // Pila con arreglo para operandos y resultados parciales
    int tope;                 // Índice del tope (-1 si está vacía)
} PilaNumeros;

// -------------------- UTILIDADES DE CADENA Y FORMATO --------------------

/*
- Elimina los caracteres de salto de línea ('\n' y '\r') al final de la cadena.
 */
void quitarSaltosDeLinea(char *linea)
{
    // Ej: "(2 + 3) * (10 - 8 / 4)\n" -> "(2 + 3) * (10 - 8 / 4)"
    int posicion = strlen(linea) - 1; // inicia en el caracter final de la cadena
    while (posicion >= 0 && (linea[posicion] == '\n' || linea[posicion] == '\r'))
    {
        linea[posicion] = '\0';
        posicion--;
    }
}

/*
- Retorna true si la cadena está vacía o solo contiene espacios en blanco.
 */
bool esLineaVacia(const char *linea)
{
    // Ej: "   " -> true (termina el programa) | "(2 + 3)" -> false
    for (int i = 0; linea[i] != '\0'; i++)
    {
        if (!isspace((unsigned char)linea[i])) // con que un caracter no sea espacio
        {
            return false; // se considera no vacia
        }
    }
    return true;
}

/*
- Verifica si el usuario escribió la palabra "salir" (sin importar mayúsculas
- ni espacios alrededor) para terminar la ejecución del programa.
 */
bool esComandoSalir(const char *linea)
{
    // Avanza sobre espacios iniciales (ej: "  Salir  ")
    //                                        ^
    int inicio = 0;
    while (linea[inicio] != '\0' && isspace((unsigned char)linea[inicio]))
    {
        inicio++;
    }

    // Copia la palabra en minúsculas a un pequeño buffer temporal
    char palabra[16];
    int k = 0;
    while (linea[inicio] != '\0' && !isspace((unsigned char)linea[inicio]) && k < 15)
    {
        palabra[k++] = (char)tolower((unsigned char)linea[inicio++]);
    }
    palabra[k] = '\0'; // coloca el caracter nulo terminador al final

    // Si hay más texto después de la palabra, no es el comando "salir"
    while (linea[inicio] != '\0')
    {
        if (!isspace((unsigned char)linea[inicio]))
        {
            return false;
        }
        inicio++;
    }

    return strcmp(palabra, "salir") == 0;
}

/*
- Convierte valores extremadamente cercanos a cero (incluyendo -0.0) en 0.0 puro.
 */
double normalizarCero(double valor)
{
    if (valor > -EPSILON_CERO && valor < EPSILON_CERO)
    {
        return 0.0;
    }
    return valor;
}

/*
- Imprime un número entero sin decimales extra y un decimal con su parte fraccionaria.
 */
void imprimirNumero(double valor)
{
    // Ej: 40.0 -> "40" | 3.5 -> "3.5" | -4.0 -> "-4"
    printf("%.10g", normalizarCero(valor));
}

/*
- Indica si un carácter corresponde a uno de los cuatro operadores aritméticos.
 */
bool esOperador(char c)
{
    return (c == '+' || c == '-' || c == '*' || c == '/');
}

/*
- Retorna la precedencia numérica de un operador aritmético.
- Multiplicación y división (2) tienen mayor precedencia que suma y resta (1).
 */
int obtenerPrecedencia(char operador)
{
    if (operador == '+' || operador == '-')
    {
        return 1; // menor precedencia
    }
    if (operador == '*' || operador == '/')
    {
        return 2; // mayor precendencia
    }
    return 0;
}

/*
- Imprime en consola un token individual (número o símbolo).
 */
void imprimirToken(Token t)
{
    if (t.tipo == TOKEN_NUMERO)
    {
        imprimirNumero(t.valor);
    }
    else
    {
        printf("%c", t.simbolo);
    }
}

/*
- Imprime todos los tokens de una lista separados por un espacio.
 */
void imprimirListaTokens(const ListaTokens *lista)
{
    // Ej posfija: "2 3 + 10 8 4 / - *" (sin espacio extra al final)
    for (int i = 0; i < lista->cantidad; i++)
    {
        imprimirToken(lista->datos[i]);
        if (i + 1 < lista->cantidad)
        {
            printf(" ");
        }
    }
}

// -------------------- GESTIÓN DE LISTA DE TOKENS --------------------

/*
- Inicializa una lista de tokens vacía.
 */
void inicializarListaTokens(ListaTokens *lista)
{
    lista->cantidad = 0;
}

/*
- Crea un token de tipo numérico a partir de un valor double.
 */
Token crearTokenNumero(double valor)
{
    Token t;
    t.tipo = TOKEN_NUMERO;
    t.valor = valor;
    t.simbolo = '\0';
    return t;
}

/*
- Crea un token de tipo operador o paréntesis a partir de su símbolo.
 */
Token crearTokenSimbolo(TipoToken tipo, char simbolo)
{
    Token t;
    t.tipo = tipo;
    t.valor = 0.0;
    t.simbolo = simbolo;
    return t;
}

/*
- Agrega un token al final de la lista, verificando que no exceda la capacidad.
 */
bool agregarToken(ListaTokens *lista, Token t)
{
    if (lista->cantidad >= MAX_TOKENS)
    {
        fprintf(stderr, "Error: la expresión supera el máximo de %d tokens.\n", MAX_TOKENS);
        return false;
    }
    lista->datos[lista->cantidad] = t;
    lista->cantidad++;
    return true;
}

// -------------------- PILA DE OPERADORES (CON ARREGLO) --------------------

/*
- Inicializa la pila de operadores en estado vacío (tope = -1).
 */
void inicializarPilaOp(PilaOperadores *pila)
{
    pila->tope = -1;
}

/*
- Retorna true si no hay operadores almacenados en la pila.
 */
bool pilaOpVacia(const PilaOperadores *pila)
{
    return pila->tope == -1;
}

/*
- Inserta un token (operador o '(') en el tope de la pila.
 */
void apilarOp(PilaOperadores *pila, Token t)
{
    if (pila->tope + 1 >= MAX_TOKENS)
    {
        fprintf(stderr, "Error: desbordamiento en la pila de operadores.\n");
        exit(EXIT_FAILURE);
    }
    pila->datos[++(pila->tope)] = t;
}

/*
- Extrae y retorna el token en el tope de la pila de operadores.
 */
Token desapilarOp(PilaOperadores *pila)
{
    return pila->datos[(pila->tope)--];
}

/*
- Consulta el token en el tope de la pila de operadores sin retirarlo.
 */
Token verTopeOp(const PilaOperadores *pila)
{
    return pila->datos[pila->tope];
}

// -------------------- PILA DE NODOS DEL ÁRBOL (CON ARREGLO) --------------------

/*
- Inicializa la pila de nodos del árbol en estado vacío.
 */
void inicializarPilaNodos(PilaNodos *pila)
{
    pila->tope = -1;
}

/*
- Retorna true si la pila de nodos está vacía.
 */
bool pilaNodosVacia(const PilaNodos *pila)
{
    return pila->tope == -1;
}

/*
- Inserta el apuntador de un nodo (o raíz de subárbol) en la pila.
 */
void apilarNodo(PilaNodos *pila, NodoArbol *nodo)
{
    if (pila->tope + 1 >= MAX_TOKENS)
    {
        fprintf(stderr, "Error: desbordamiento en la pila de nodos.\n");
        exit(EXIT_FAILURE);
    }
    pila->datos[++(pila->tope)] = nodo;
}

/*
- Extrae y retorna el apuntador del nodo ubicado en el tope de la pila.
 */
NodoArbol *desapilarNodo(PilaNodos *pila)
{
    return pila->datos[(pila->tope)--];
}

// -------------------- PILA DE NÚMEROS (CON ARREGLO) --------------------

/*
- Inicializa la pila de números en estado vacío.
 */
void inicializarPilaNum(PilaNumeros *pila)
{
    pila->tope = -1;
}

/*
- Inserta un valor numérico en el tope de la pila de evaluación.
 */
void apilarNum(PilaNumeros *pila, double valor)
{
    if (pila->tope + 1 >= MAX_TOKENS)
    {
        fprintf(stderr, "Error: desbordamiento en la pila de números.\n");
        exit(EXIT_FAILURE);
    }
    pila->datos[++(pila->tope)] = valor;
}

/*
- Extrae y retorna el valor numérico ubicado en el tope de la pila.
 */
double desapilarNum(PilaNumeros *pila)
{
    return pila->datos[(pila->tope)--];
}

/*
- Muestra el contenido completo de la pila de números desde el fondo hasta el tope.
 */
void imprimirPilaNum(const PilaNumeros *pila)
{
    // Ej tras apilar 5, 10, 8 y 4: "[5, 10, 8, 4]"
    printf("[");
    for (int i = 0; i <= pila->tope; i++)
    {
        imprimirNumero(pila->datos[i]);
        if (i < pila->tope)
        {
            printf(", ");
        }
    }
    printf("]");
}

// -------------------- ETAPA 1: TOKENIZAR --------------------

/*
- Extrae un número completo (entero o decimal) a partir de la posición *indice
- y actualiza *indice para apuntar justo después del último dígito leído.
 */
double leerNumeroDesdeCadena(const char *expresion, int *indice)
{
    // Ej: cuando expresion[*indice] apunta a "10 - 8 / 4)"
    // strtod lee 10.0 y deja 'fin' apuntando al espacio después del '0'
    char *fin = NULL;
    double valor = strtod(&expresion[*indice], &fin);
    *indice = (int)(fin - expresion); // calcula índice por aritmética de punteros
    return valor;
}

/*
- Identifica el tipo de token correspondiente a un símbolo no numérico.
 */
TipoToken clasificarSimbolo(char c)
{
    if (c == '(')
    {
        return TOKEN_PAREN_IZQ;
    }
    if (c == ')')
    {
        return TOKEN_PAREN_DER;
    }
    return TOKEN_OPERADOR;
}

/*
- Etapa 1: convierte la cadena de entrada en una lista secuencial de tokens
- (números enteros/decimales, operadores y paréntesis), ignorando los espacios.
 */
bool tokenizar(const char *expresion, ListaTokens *salida)
{
    // Ej entrada: "(2 + 3) * (10 - 8 / 4)"
    // Salida:     ['(', 2, '+', 3, ')', '*', '(', 10, '-', 8, '/', 4, ')']
    inicializarListaTokens(salida);
    int i = 0;

    while (expresion[i] != '\0') // recorre caracter por caracter
    {
        char actual = expresion[i];

        // Ignora espacios y tabulaciones
        if (isspace((unsigned char)actual)) // el actual es blank
        {
            i++;
            continue; // lo saltamos
        }

        // Si inicia con dígito o punto decimal (ej: "10" o "3.5"), lee el número completo
        if (isdigit((unsigned char)actual) || actual == '.')
        {
            double numero = leerNumeroDesdeCadena(expresion, &i); // extrae el número y actualiza 'i'
            if (!agregarToken(salida, crearTokenNumero(numero)))  // no se pudo agregar el token
            {
                return false; // falló la tokenización en algún punto
            }
            continue; // se pasa a analizar el caracter desde donde se quedó el índice 'i' actualizado
        }

        // Si es operador (+, -, *, /) o paréntesis ('(', ')')
        if (esOperador(actual) || actual == '(' || actual == ')')
        {
            TipoToken tipo = clasificarSimbolo(actual);
            if (!agregarToken(salida, crearTokenSimbolo(tipo, actual))) // no se pudo agregar el token
            {
                return false; // falló la tokenización en algún punto
            }
            i++;      // se actualiza el índice
            continue; // pasamos a analizar el siguiente caracter de la expresión
        }

        // si no se reconoce el caracter la tokenización se da por fallida
        fprintf(stderr, "Error: carácter no válido '%c' en la expresión.\n", actual);
        return false;
    } // se terminó de analizar toda la expresión

    // Se informa si hubo tokenización o la salida está vacía
    return salida->cantidad > 0;
}

// -------------------- ETAPA 2: CONVERSIÓN A POSFIJA --------------------

/*
- Determina si el operador en el tope de la pila debe salir antes de apilar
- el operador actual. Usa '>=' porque +, -, * y / son asociativos por la izquierda.
 */
bool debeDesapilarOperador(const PilaOperadores *pila, char opActual)
{
    if (pilaOpVacia(pila)) // comprobación de seguridad (no tiene caso verificar nada)
    {
        return false;
    }

    Token tope = verTopeOp(pila); // nada más lo queremos ver para ver que tipo es
    if (tope.tipo != TOKEN_OPERADOR)
    {
        return false; // Si el tope es '(', no se desapila
    }

    // Ej en "10 - 3 - 2": al llegar el segundo '-', el tope es '-' (1 >= 1 -> true)
    // Ej en "10 - 8 / 4": al llegar '/', el tope es '-' (1 >= 2 -> false)
    return obtenerPrecedencia(tope.simbolo) >= obtenerPrecedencia(opActual);
}

/*
- Al encontrar un ')', extrae operadores de la pila hacia la salida posfija
- hasta encontrar y descartar su '(' correspondiente.
 */
void vaciarHastaParentesisIzq(PilaOperadores *pila, ListaTokens *posfija)
{
    // Ej en "(10 - 8 / 4)": al llegar ')', saca '/' y luego '-', y descarta '('
    while (!pilaOpVacia(pila) && verTopeOp(pila).tipo != TOKEN_PAREN_IZQ)
    {
        agregarToken(posfija, desapilarOp(pila));
    }

    if (!pilaOpVacia(pila) && verTopeOp(pila).tipo == TOKEN_PAREN_IZQ)
    {
        desapilarOp(pila); // Descarta el '(' (la posfija no lleva paréntesis)
    }
}

/*
- Al terminar de recorrer la entrada infija, vacía todos los operadores que
- quedaron pendientes en la pila hacia la salida posfija.
 */
void vaciarRestoOperadores(PilaOperadores *pila, ListaTokens *posfija)
{
    // Ej al terminar "(2 + 3) * (10 - 8 / 4)", en la pila quedaba '*' -> sale al final
    while (!pilaOpVacia(pila))
    {
        agregarToken(posfija, desapilarOp(pila));
    }
}

/*
- Etapa 2: transforma una lista de tokens en notación infija a notación posfija
- usando el algoritmo de pila de operadores (Shunting-yard).
 */
void convertirAPosfija(const ListaTokens *infija, ListaTokens *posfija)
{
    // Ej entrada: ['(', 2, '+', 3, ')', '*', '(', 10, '-', 8, '/', 4, ')']
    // Ej salida:  [2, 3, '+', 10, 8, 4, '/', '-', '*']
    PilaOperadores pila;
    inicializarPilaOp(&pila);
    inicializarListaTokens(posfija);

    for (int i = 0; i < infija->cantidad; i++) // recorrer todos los elementos de la infija
    {
        Token actual = infija->datos[i];

        if (actual.tipo == TOKEN_NUMERO)
        {
            // Los operandos pasan directo a la salida en el mismo orden
            agregarToken(posfija, actual);
        }
        else if (actual.tipo == TOKEN_PAREN_IZQ)
        {
            // '(' marca el inicio de una subexpresión agrupada en la pila
            apilarOp(&pila, actual);
        }
        else if (actual.tipo == TOKEN_PAREN_DER)
        {
            vaciarHastaParentesisIzq(&pila, posfija);
        }
        else if (actual.tipo == TOKEN_OPERADOR)
        {
            // Saca primero operadores de mayor o igual precedencia antes de apilar este
            while (debeDesapilarOperador(&pila, actual.simbolo))
            {
                agregarToken(posfija, desapilarOp(&pila));
            }
            apilarOp(&pila, actual);
        }
    }

    vaciarRestoOperadores(&pila, posfija);
}

// -------------------- ETAPA 3: ÁRBOL DE EXPRESIÓN --------------------

/*
- Reserva memoria dinámica (malloc) para un nodo del árbol e inicializa sus hijos en NULL.
 */
NodoArbol *crearNodoArbol(Token token)
{
    NodoArbol *nuevo = (NodoArbol *)malloc(sizeof(NodoArbol));
    if (nuevo == NULL) // comprobación rápida de asiganción de memoria exitosa
    {
        fprintf(stderr, "Error: no fue posible reservar memoria para un nodo del árbol.\n");
        exit(EXIT_FAILURE);
    }

    nuevo->token = token; // el "valor del nodo del árbol (operador u operando)"
    nuevo->izquierdo = NULL;
    nuevo->derecho = NULL;
    return nuevo;
}

/*
- Libera recursivamente en postorden toda la memoria reservada para el árbol.
- Se liberan primero los hijos y al final el nodo padre para evitar fugas.
 */
void liberarArbol(NodoArbol *raiz)
{
    if (raiz == NULL)
    {
        return;
    }

    liberarArbol(raiz->izquierdo);
    liberarArbol(raiz->derecho);
    free(raiz);
}

/*
- Etapa 3: construye el árbol binario de expresión a partir de la lista posfija
- usando una pila de nodos. Cada número crea una hoja; cada operador desapila
- primero el hijo derecho y después el hijo izquierdo.
 */
NodoArbol *construirArbol(const ListaTokens *posfija)
{
    // Ej con "2 3 + 10 8 4 / - *":
    //   - 2, 3 -> se apilan como hojas
    //   - '+'  -> der = 3, izq = 2 -> se apila subárbol (+ 2 3)
    //   - 10, 8, 4 -> se apilan como hojas
    //   - '/'  -> der = 4, izq = 8 -> se apila subárbol (/ 8 4)
    //   - '-'  -> der = (/ 8 4), izq = 10 -> se apila (- 10 (/ 8 4))
    //   - '*'  -> der = (- 10 (/ 8 4)), izq = (+ 2 3) -> raíz final
    PilaNodos pila; // para recordar operandos y subárboles pendientes en orden inverso al que llegaron
    inicializarPilaNodos(&pila);

    for (int i = 0; i < posfija->cantidad; i++) // ir recorriendo la posfija token a token
    {
        Token actual = posfija->datos[i];

        if (actual.tipo == TOKEN_NUMERO)
        {
            apilarNodo(&pila, crearNodoArbol(actual));
        }
        else if (actual.tipo == TOKEN_OPERADOR)
        {
            // Orden estricto: el último en entrar a la pila es el operando DERECHO
            NodoArbol *hijoDerecho = desapilarNodo(&pila);
            NodoArbol *hijoIzquierdo = desapilarNodo(&pila);

            NodoArbol *nodoOperador = crearNodoArbol(actual);
            nodoOperador->izquierdo = hijoIzquierdo;
            nodoOperador->derecho = hijoDerecho;

            apilarNodo(&pila, nodoOperador);
        }
    }

    return pilaNodosVacia(&pila) ? NULL : desapilarNodo(&pila);
}

// -------------------- ETAPA 4: RECORRIDOS Y DIBUJO DEL ÁRBOL --------------------

/*
- Decide si el subárbol 'hijo' requiere encerrarse entre paréntesis al imprimirse
- en inorden dentro de su 'padre', agregando únicamente los necesarios para
- conservar el significado matemático de la expresión.
 */
bool necesitaParentesis(const NodoArbol *padre, const NodoArbol *hijo, bool esDerecho)
{
    // Una hoja (número) nunca necesita paréntesis
    if (hijo == NULL || hijo->token.tipo != TOKEN_OPERADOR)
    {
        return false;
    }

    int precPadre = obtenerPrecedencia(padre->token.simbolo);
    int precHijo = obtenerPrecedencia(hijo->token.simbolo);

    // Si el hijo tiene menor precedencia que el padre, siempre lleva paréntesis
    // Ej: padre '*' (2), hijo '+' (1) -> "(2 + 3) * ..."
    if (precHijo < precPadre)
    {
        return true;
    }

    // Si tienen la misma precedencia y es hijo derecho de '-' o '/', necesita paréntesis
    // porque la resta y la división no son asociativas: ej "10 - (3 - 2)" != "10 - 3 - 2"
    if (esDerecho && precHijo == precPadre &&
        (padre->token.simbolo == '-' || padre->token.simbolo == '/'))
    {
        return true;
    }

    return false;
}

/*
- Recorre el árbol en inorden (Izquierdo - Raíz - Derecho), imprimiendo la
- expresión infija equivalente con solo los paréntesis necesarios.
 */
void recorrerInorden(const NodoArbol *raiz)
{
    // Ej en el árbol de "(2 + 3) * (10 - 8 / 4)":
    //   Imprime "(2 + 3) * (10 - 8 / 4)"
    if (raiz == NULL)
    {
        return;
    }

    if (raiz->token.tipo == TOKEN_NUMERO)
    {
        imprimirToken(raiz->token);
        return;
    }

    // Subárbol izquierdo
    bool parenIzq = necesitaParentesis(raiz, raiz->izquierdo, false);
    if (parenIzq)
    {
        printf("(");
    }
    recorrerInorden(raiz->izquierdo);
    if (parenIzq)
    {
        printf(")");
    }

    // Operador raíz
    printf(" %c ", raiz->token.simbolo);

    // Subárbol derecho
    bool parenDer = necesitaParentesis(raiz, raiz->derecho, true);
    if (parenDer)
    {
        printf("(");
    }
    recorrerInorden(raiz->derecho);
    if (parenDer)
    {
        printf(")");
    }
}

/*
- Recorre el árbol en postorden (Izquierdo - Derecho - Raíz), lo que regenera
- exactamente la notación posfija de la expresión.
 */
void recorrerPostorden(const NodoArbol *raiz, bool *esPrimero)
{
    // Ej en el árbol guía: visita 2, 3, +, 10, 8, 4, /, -, *
    if (raiz == NULL)
    {
        return;
    }

    recorrerPostorden(raiz->izquierdo, esPrimero);
    recorrerPostorden(raiz->derecho, esPrimero);

    if (!(*esPrimero))
    {
        printf(" ");
    }
    imprimirToken(raiz->token);
    *esPrimero = false;
}

/*
- Imprime recursivamente un subárbol con sangría jerárquica y conectores,
- distinguiendo claramente cada nivel y si un nodo es hijo izquierdo (I) o derecho (D).
 */
void dibujarSubarbol(const NodoArbol *nodo, const char *prefijo, bool esUltimo, const char *lado)
{
    if (nodo == NULL)
    {
        return;
    }

    printf("%s%s (%s) ", prefijo, esUltimo ? "└──" : "├──", lado);
    imprimirToken(nodo->token);
    printf("\n");

    // Prepara el prefijo del siguiente nivel (mantiene línea vertical si aún hay hermanos)
    char nuevoPrefijo[BUFFER_LINEA];
    snprintf(nuevoPrefijo, sizeof(nuevoPrefijo), "%s%s", prefijo, esUltimo ? "    " : "│   ");

    if (nodo->izquierdo != NULL || nodo->derecho != NULL)
    {
        dibujarSubarbol(nodo->izquierdo, nuevoPrefijo, nodo->derecho == NULL, "I");
        dibujarSubarbol(nodo->derecho, nuevoPrefijo, true, "D");
    }
}

/*
- Dibuja el árbol binario completo partiendo de su nodo raíz.
 */
void dibujarArbol(const NodoArbol *raiz)
{
    if (raiz == NULL)
    {
        printf("  (árbol vacío)\n");
        return;
    }

    printf("  ");
    imprimirToken(raiz->token);
    printf(" (raíz)\n");

    if (raiz->izquierdo != NULL || raiz->derecho != NULL)
    {
        dibujarSubarbol(raiz->izquierdo, "  ", raiz->derecho == NULL, "I");
        dibujarSubarbol(raiz->derecho, "  ", true, "D");
    }
}

/*
- Etapa 4: coordina la impresión de los recorridos inorden y postorden,
- así como la representación gráfica del árbol de expresión.
 */
void mostrarRecorridosYArbol(const NodoArbol *raiz)
{
    printf("Inorden:   ");
    recorrerInorden(raiz);
    printf("\n");

    printf("Postorden: ");
    bool esPrimero = true;
    recorrerPostorden(raiz, &esPrimero);
    printf("\n");

    printf("Árbol:\n");
    dibujarArbol(raiz);
}

// -------------------- ETAPA 5: EVALUACIÓN CON PILA --------------------

/*
- Aplica la operación aritmética binaria (izquierdo <operador> derecho).
 */
double aplicarOperacion(double izquierdo, double derecho, char operador)
{
    switch (operador)
    {
    case '+':
        return izquierdo + derecho;
    case '-':
        return izquierdo - derecho;
    case '*':
        return izquierdo * derecho;
    case '/':
        if (derecho == 0.0)
        {
            fprintf(stderr, "Error: división entre cero detectada.\n");
            exit(EXIT_FAILURE);
        }
        return izquierdo / derecho;
    default:
        return 0.0;
    }
}

/*
- Formatea en una cadena un token numérico para alinear las columnas de la traza.
 */
void formatearNumero(double valor, char *destino, size_t tamano)
{
    snprintf(destino, tamano, "%.10g", normalizarCero(valor));
}

/*
- Muestra una línea de la tabla de evaluación cuando se apila un operando numérico.
 */
void imprimirPasoApilar(double valor, const PilaNumeros *pila)
{
    // Ej: "  10     apilar                 [5, 10]"
    char textoNum[32];
    formatearNumero(valor, textoNum, sizeof(textoNum));

    printf("  %-8s %-24s ", textoNum, "apilar");
    imprimirPilaNum(pila);
    printf("\n");
}

/*
- Muestra una línea de la tabla de evaluación cuando se ejecuta un operador.
 */
void imprimirPasoOperacion(char operador, double izq, double der, double res, const PilaNumeros *pila)
{
    // Ej: "  /      8 / 4 = 2              [5, 10, 2]"
    char textoIzq[32];
    char textoDer[32];
    char textoRes[32];
    char operacion[128];

    formatearNumero(izq, textoIzq, sizeof(textoIzq));
    formatearNumero(der, textoDer, sizeof(textoDer));
    formatearNumero(res, textoRes, sizeof(textoRes));
    snprintf(operacion, sizeof(operacion), "%s %c %s = %s",
             textoIzq, operador, textoDer, textoRes);

    printf("  %-8c %-24s ", operador, operacion);
    imprimirPilaNum(pila);
    printf("\n");
}

/*
- Etapa 5: evalúa la expresión posfija utilizando una pila de números con arreglo
- e imprime el estado de la pila después de procesar cada símbolo.
 */
double evaluarPosfija(const ListaTokens *posfija)
{
    // Ej con "2 3 + 10 8 4 / - *":
    //   2  apilar      [2]
    //   3  apilar      [2, 3]
    //   +  2 + 3 = 5   [5]
    //   ...
    //   *  5 * 8 = 40  [40]  -> retorna 40.0
    PilaNumeros pila;
    inicializarPilaNum(&pila);

    printf("Evaluación:\n");

    for (int i = 0; i < posfija->cantidad; i++)
    {
        Token actual = posfija->datos[i];

        if (actual.tipo == TOKEN_NUMERO)
        {
            apilarNum(&pila, actual.valor);
            imprimirPasoApilar(actual.valor, &pila);
        }
        else if (actual.tipo == TOKEN_OPERADOR)
        {
            // Al desapilar: el primero en salir es el operando DERECHO y luego el IZQUIERDO
            double operandoDerecho = desapilarNum(&pila);
            double operandoIzquierdo = desapilarNum(&pila);
            double resultadoParcial = aplicarOperacion(operandoIzquierdo,
                                                       operandoDerecho,
                                                       actual.simbolo);
            apilarNum(&pila, resultadoParcial);
            imprimirPasoOperacion(actual.simbolo, operandoIzquierdo,
                                  operandoDerecho, resultadoParcial, &pila);
        }
    }

    return desapilarNum(&pila);
}

// -------------------- COORDINACIÓN Y FUNCIÓN PRINCIPAL --------------------

/*
- Ejecuta en orden las cinco etapas requeridas para una expresión infija
- y libera al finalizar la memoria dinámica del árbol de expresión.
 */
void procesarExpresion(const char *expresion)
{
    ListaTokens infija;
    ListaTokens posfija;

    // 1) Tokenizar la cadena de entrada
    if (!tokenizar(expresion, &infija))
    {
        return;
    }

    printf("\nExpresión: %s\n", expresion);

    // 2) Convertir de infija a posfija con pila de operadores
    convertirAPosfija(&infija, &posfija);
    printf("Posfija:   ");
    imprimirListaTokens(&posfija);
    printf("\n");

    // 3) Construir el árbol binario de expresión desde la posfija
    NodoArbol *raiz = construirArbol(&posfija);

    // 4) Mostrar recorridos inorden y postorden, y dibujar el árbol
    mostrarRecorridosYArbol(raiz);

    // 5) Evaluar la expresión posfija con pila de números paso a paso
    double resultado = evaluarPosfija(&posfija);
    printf("Resultado: ");
    imprimirNumero(resultado);
    printf("\n");

    // Liberar la memoria dinámica de todos los nodos del árbol
    liberarArbol(raiz);
}

/*
- Muestra el encabezado inicial con las instrucciones básicas de uso
- y los comandos para finalizar la ejecución del programa.
 */
void mostrarBienvenida(void)
{
    printf("==========================================================\n");
    printf("       CALCULADORA DE EXPRESIONES EN NOTACIÓN POSFIJA     \n");
    printf("==========================================================\n");
    printf("Operadores válidos: +, -, *, / y paréntesis ( )\n");
    printf("Soporta números enteros y decimales.\n");
    printf("Para terminar, presiona ENTER en una línea vacía o escribe \"salir\".\n");
}

/*
- Imprime el indicador de entrada para solicitar la siguiente expresión
- y vacía el buffer de salida para asegurar que se muestre de inmediato.
 */
void mostrarPrompt(void)
{
    printf("\nExpresión > ");
    fflush(stdout);
}

/*
- Punto de entrada: lee una expresión aritmética por línea desde stdin
- hasta recibir una línea vacía, la palabra "salir" o el fin de archivo (EOF).
 */
int main(void)
{
    char linea[BUFFER_LINEA];

    // Presenta las instrucciones una sola vez y solicita la primera expresión
    mostrarBienvenida();
    mostrarPrompt();

    // Lee una expresión por línea hasta recibir EOF (Ctrl+D / Ctrl+Z)
    while (fgets(linea, sizeof(linea), stdin) != NULL)
    {
        // Ej: "(2 + 3) * (10 - 8 / 4)\n" -> "(2 + 3) * (10 - 8 / 4)"
        quitarSaltosDeLinea(linea);

        // Condición de salida: línea vacía (solo ENTER) o palabra "salir"
        if (esLineaVacia(linea) || esComandoSalir(linea))
        {
            break;
        }

        // Ejecuta las 5 etapas (tokenizar, posfija, árbol, recorridos, evaluar)
        procesarExpresion(linea);

        // Solicita la siguiente expresión antes de volver a evaluar fgets()
        mostrarPrompt();
    }

    return EXIT_SUCCESS;
}
