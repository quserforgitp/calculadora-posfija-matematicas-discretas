# Calculadora de Expresiones en Notación Posfija

**Materia:** Matemáticas Discretas  
**Institución:** Facultad de Ingeniería Eléctrica, Universidad Michoacana de San Nicolás de Hidalgo (UMSNH)  
**Profesora:** Dra. Violeta Medina Ríos  
**Equipo:**
- Helios Barrera Hernández
- Sebastián Vargas Mosqueda
- Edson Alejandro Sáyago Morales

---

## Descripción

Programa en lenguaje C (estándar C99) que lee expresiones aritméticas en notación infija —con números enteros o decimales, operadores `+`, `-`, `*`, `/` y paréntesis— y ejecuta cinco etapas secuenciales para cada expresión:

1. **Tokenización (`tokenizar`):** separa la cadena de entrada en números, operadores y paréntesis, ignorando los espacios en blanco.
2. **Conversión a notación posfija (`convertirAPosfija`):** aplica el algoritmo de pila de operadores (implementada con arreglos), respetando precedencia (`*` y `/` sobre `+` y `-`) y asociatividad por la izquierda.
3. **Construcción del árbol de expresión (`construirArbol`):** arma un árbol binario dinámico (`struct` y `malloc`) a partir de la posfija mediante una pila de nodos con arreglos.
4. **Recorridos y dibujo del árbol (`mostrarRecorridosYArbol`):** muestra el recorrido **inorden** (con únicamente los paréntesis necesarios), el recorrido **postorden** y una representación jerárquica del árbol indicando la raíz, los niveles y los hijos izquierdo `(I)` y derecho `(D)`.
5. **Evaluación con pila (`evaluarPosfija`):** evalúa la expresión posfija utilizando una pila de números con arreglos e imprime el estado de la pila después de cada símbolo. Al finalizar cada expresión se libera la memoria del árbol con `free`.

---

## Requisitos

- Compilador de C compatible con **C99 o posterior** (por ejemplo, `gcc`).
- Únicamente se utiliza la biblioteca estándar de C (`stdio.h`, `stdlib.h`, `string.h`, `ctype.h` y `stdbool.h`).

---

## Compilación

Desde una terminal ubicada en la carpeta que contiene `calculadora.c`, ejecuta:

```bash
gcc -std=c99 -Wall -o calculadora calculadora.c
```

También compila sin advertencias con banderas adicionales:

```bash
gcc -std=c99 -Wall -Wextra -o calculadora calculadora.c
```

---

## Ejecución y uso

### Linux / macOS
```bash
./calculadora
```

### Windows (CMD / PowerShell / Git Bash)
```bash
calculadora.exe
```

Una vez iniciado el programa:
- Ingresa una expresión aritmética por línea y presiona **ENTER**.
- Se aceptan números enteros y decimales, paréntesis `(` `)` y los cuatro operadores binarios `+`, `-`, `*`, `/` (el guion `-` se utiliza como operador de resta).
- Para terminar la ejecución, presiona **ENTER** en una línea vacía o escribe `salir`.

---

## Ejemplo de uso

Al ejecutar `./calculadora` e ingresar la expresión `(12 - 1) / 4 - 3`, seguida de `salir`:

```text
==========================================================
       CALCULADORA DE EXPRESIONES EN NOTACIÓN POSFIJA     
==========================================================
Operadores válidos: +, -, *, / y paréntesis ( )
Soporta números enteros y decimales.
Para terminar, presiona ENTER en una línea vacía o escribe "salir".

Expresión > (12 - 1) / 4 - 3

Expresión: (12 - 1) / 4 - 3
Posfija:   12 1 - 4 / 3 -
Inorden:   (12 - 1) / 4 - 3
Postorden: 12 1 - 4 / 3 -
Árbol:
  - (raíz)
  ├── (I) /
  │   ├── (I) -
  │   │   ├── (I) 12
  │   │   └── (D) 1
  │   └── (D) 4
  └── (D) 3
Evaluación:
  12       apilar                   [12]
  1        apilar                   [12, 1]
  -        12 - 1 = 11              [11]
  4        apilar                   [11, 4]
  /        11 / 4 = 2.75            [2.75]
  3        apilar                   [2.75, 3]
  -        2.75 - 3 = -0.25         [-0.25]
Resultado: -0.25

Expresión > salir
```

---

## Casos de prueba verificados

| # | Entrada (infija) | Posfija esperada | Inorden esperado | Resultado |
| :-: | :--- | :--- | :--- | :-: |
| 1 | `2 + 3 * 4` | `2 3 4 * +` | `2 + 3 * 4` | `14` |
| 2 | `(2 + 3) * (10 - 8 / 4)` | `2 3 + 10 8 4 / - *` | `(2 + 3) * (10 - 8 / 4)` | `40` |
| 3 | `8 - (2 * (3 + (6 / 2)))` | `8 2 3 6 2 / + * -` | `8 - 2 * (3 + 6 / 2)` | `-4` |
| 4 | `10 - 3 - 2` | `10 3 - 2 -` | `10 - 3 - 2` | `5` |
| 5 | `3.5 * 2` | `3.5 2 *` | `3.5 * 2` | `7` |