import time
from typing import List

import random
aux = []
aux.append(2)
aux.append(3)
aux.append(5)
aux.append(7)


# =======================
# A) Funções do Sistema Criptográfico
# =======================

def GEN(seed: list[int]) -> list[int]:
    """
    Gera a chave K de tamanho 4 * len(seed).
    Cada bloco é obtido aplicando XOR entre a seed
    e os bits mais significativos de aux[i].
    """
    if not all(b in (0, 1) for b in seed):
        raise ValueError("Seed deve ser binária")

    n = len(seed)

    if len(aux) != 4:
        raise ValueError("aux deve ter 4 inteiros (um por bloco)")

    K = []

    for block in range(4):
        a = aux[block]

        for j in range(n):
            aux_bit = (a >> (n - 1 - j)) & 1
            bit = seed[j] ^ aux_bit
            K.append(bit)

    return K

def ENC(K: List[int], M: List[int]) -> List[int]:
    if len(K) != len(M):
        raise ValueError("K e M devem ter o mesmo tamanho")

    n = len(K) // 4
    num_blocks = 4

    # Divide em blocos
    blocks = [M[i*n:(i+1)*n] for i in range(num_blocks)]

    # 1) XOR por bloco com chave deslocada (posição ORIGINAL)
    for i in range(num_blocks):
        for j in range(n):
            blocks[i][j] ^= K[(i*n + j) % len(K)]

    # 2) Gera pesos dependentes da chave (um por bloco)
    weights = []
    for i in range(num_blocks):
        s = 0
        for j in range(n):
            s = (s << 1) ^ K[(i*n + j) % len(K)]
        weights.append((s, i))  # guarda posição original

    # 3) Ordena → PERMUTAÇÃO BIJETIVA
    weights.sort()
    perm = [idx for _, idx in weights]

    # Aplica permutação
    permuted = [blocks[i] for i in perm]

    # 4) Junta blocos
    C = []
    for b in permuted:
        C.extend(b)

    # 5) Encadeamento (difusão)
    for i in range(1, len(C)):
        C[i] ^= C[i - 1]

    return C

def DEC(K: List[int], C: List[int]) -> List[int]:
    if len(K) != len(C):
        raise ValueError("K e C devem ter o mesmo tamanho")

    n = len(K) // 4
    num_blocks = 4

    # 1) Copia cifra
    C_dec = C.copy()

    # 2) Desfaz encadeamento
    for i in reversed(range(1, len(C_dec))):
        C_dec[i] ^= C_dec[i - 1]

    # 3) Divide em blocos
    blocks_perm = [C_dec[i*n:(i+1)*n] for i in range(num_blocks)]

    # 4) Recria pesos
    weights = []
    for i in range(num_blocks):
        s = 0
        for j in range(n):
            s = (s << 1) ^ K[(i*n + j) % len(K)]
        weights.append((s, i))

    weights.sort()
    perm = [idx for _, idx in weights]

    # 5) Inverte permutação
    blocks = [None] * num_blocks
    for final_pos, original_pos in enumerate(perm):
        blocks[original_pos] = blocks_perm[final_pos]

    # 6) Desfaz XOR por bloco
    for i in range(num_blocks):
        for j in range(n):
            blocks[i][j] ^= K[(i*n + j) % len(K)]

    # 7) Junta
    original = []
    for b in blocks:
        original.extend(b)

    return original

# =======================
# B) Funções de Avaliação
# =======================

def hamming_distance(a: List[int], b: List[int]) -> int:
    return sum(x != y for x, y in zip(a, b))


# =======================
# Programa Principal
# =======================

def main():
    print("=== Esquema Criptográfico Simplificado ===")

    # seed = [1, 0, 1, 1]
    #gerar 4 bits aleatorios
    seed = [random.randint(0, 1) for _ in range(4)]
    K = GEN(seed)

    M = [0, 1, 1, 0, 1, 0, 0, 1,
         1, 1, 0, 0, 0, 1, 1, 0]

    C = ENC(K, M)
    M_dec = DEC(K, C)

    print("Seed:", seed)
    print("Chave K:", K)
    print("Mensagem M:", M)
    print("Cifra C:", C)
    print("DEC(K, C) == M ?", M_dec == M)

    # --- Tempo ---
    start = time.time()
    for _ in range(100_000):
        ENC(K, M)
    print("Tempo ENC:", time.time() - start)

    # --- Difusão ---
    M2 = M.copy()
    M2[0] ^= 1
    C2 = ENC(K, M2)
    print("Difusão (Hamming):", hamming_distance(C, C2))

    # --- Confusão ---
    seed2 = seed.copy()
    seed2[0] ^= 1
    K2 = GEN(seed2)
    C3 = ENC(K2, M)
    print("Confusão (Hamming):", hamming_distance(C, C3))


if __name__ == "__main__":
    main()
