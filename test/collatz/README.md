# 3n+1

Рассмотрим следующее преобразование целого числа `n`:

$$
f(n) = \begin{cases}
    \frac{n}{2} & 2 \mid n \\
    3 \cdot n + 1 & \text{otherwise}
\end{cases}
$$

Для некоторых стартовых значений числа `n` последовательность
чисел $n,\ f(n),\ f(f(n)), \ldots$ сходится к циклу
$1 \rightarrow 4 \rightarrow 2 \rightarrow 1$.

В файле [`collatz.cpp`](./collatz.cpp) реализуйте функцию
`Converges`, которая проверяет, сходится ли описанная выше
последовательность для данного стартового числа к
циклу $1 \rightarrow 4 \rightarrow 2 \rightarrow 1$.
