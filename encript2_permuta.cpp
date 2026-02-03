#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cmath>
#include <string>
#include <algorithm>

/* =======================
   Gerador caótico (logístico)
   ======================= */
double chaotic(double x, double r = 3.99) {
    return r * x * (1.0 - x);
}

/* =======================
   Gera número K(n) a partir da chave
   (fila circular simples)
   ======================= */
uint64_t K(const std::vector<uint8_t>& keyBits, size_t n) {
    uint64_t v = 0;
    size_t len = keyBits.size();
    for (size_t i = 0; i < len; ++i) {
        v = (v << 1) | keyBits[(n + i) % len];
    }
    return v;
}

/* =======================
   MAIN
   ======================= */
int main() {
    std::string inputBmp, outputBmp, keyHex;
    size_t x; // tamanho do bloco (bits)

    std::cout << "BMP de entrada: ";
    std::cin >> inputBmp;

    std::cout << "BMP de saída: ";
    std::cin >> outputBmp;

    std::cout << "Tamanho do bloco (bits): ";
    std::cin >> x;

    std::cout << "Chave hexadecimal: ";
    std::cin >> keyHex;

    /* =======================
       Lê BMP
       ======================= */
    std::ifstream in(inputBmp, std::ios::binary);
    if (!in) {
        std::cerr << "Erro ao abrir BMP\n";
        return 1;
    }

    std::vector<uint8_t> bmp(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>()
    );
    in.close();

    if (bmp.size() < 54) {
        std::cerr << "BMP inválido\n";
        return 1;
    }

    /* =======================
       Header BMP (54 bytes)
       ======================= */
    std::vector<uint8_t> header(bmp.begin(), bmp.begin() + 54);
    std::vector<uint8_t> image(bmp.begin() + 54, bmp.end());

    /* =======================
       Converte imagem → bits
       ======================= */
    std::vector<uint8_t> bits;
    
    bits.reserve(image.size() * 8);

    for (uint8_t b : image) {
        for (int i = 7; i >= 0; --i) {
            bits.push_back((b >> i) & 1);
        }
    }

    /* =======================
       Converte chave hex → bits
       ======================= */
    std::vector<uint8_t> keyBits;
    for (char c : keyHex) {
        uint8_t v;
        if (c >= '0' && c <= '9') v = c - '0';
        else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
        else continue;

        for (int i = 3; i >= 0; --i) {
            keyBits.push_back((v >> i) & 1);
        }
    }

    if (keyBits.size() < x) {
        std::cerr << "Chave menor que tamanho do bloco\n";

        int k =0;
        // adicionar bits ao final até ser múltiplo
        while (keyBits.size() < x) {
            keyBits.push_back(bits[(k*x) % bits.size()]);
            k++;
        }
    }


    
    /* =======================
       Permutação de blocos
       ======================= */
    size_t numBlocks = bits.size() / x;
    double chaos = (K(keyBits, 0) % 1000000) / 1000000.0;

    for (size_t n = 1; n < numBlocks; ++n) {
        chaos = chaotic(chaos);
        uint64_t kn = K(keyBits, n);
        size_t dest = (size_t)((kn + (uint64_t)(chaos * 1e9)) % numBlocks);

        for (size_t i = 0; i < x; ++i) {
            std::swap(
                bits[(n - 1) * x + i],
                bits[dest * x + i]
            );
        }
    }

    /* =======================
       XOR (encriptação)
       ======================= */
    for (size_t i = 0; i < bits.size(); ++i) {
        bits[i] ^= keyBits[i % x];
    }

    /* =======================
       Bits → bytes
       ======================= */
    std::vector<uint8_t> outImage(image.size(), 0);

    for (size_t i = 0; i < bits.size(); ++i) {
        outImage[i / 8] |= bits[i] << (7 - (i % 8));
    }

    /* =======================
       Grava BMP cifrado
       ======================= */
    std::ofstream out(outputBmp, std::ios::binary);
    out.write(reinterpret_cast<char*>(header.data()), header.size());
    out.write(reinterpret_cast<char*>(outImage.data()), outImage.size());
    out.close();

    std::cout << "Imagem cifrada gerada com sucesso!\n";
    return 0;
}
