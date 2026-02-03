#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

// ================= UTILIDADES =================

void byteToBits(uint8_t byte, std::vector<bool>& bits) {
    for (int i = 7; i >= 0; i--) {
        bits.push_back((byte >> i) & 1);
    }
}

std::vector<uint8_t> bitsToBytes(const std::vector<bool>& bits) {
    std::vector<uint8_t> bytes;
    for (size_t i = 0; i < bits.size(); i += 8) {
        uint8_t b = 0;
        for (int j = 0; j < 8 && i + j < bits.size(); j++) {
            b = (b << 1) | bits[i + j];
        }
        bytes.push_back(b);
    }
    return bytes;
}

std::vector<bool> hexToBits(const std::string& hex) {
    std::vector<bool> bits;
    for (char c : hex) {
        int v;
        if (c >= '0' && c <= '9') v = c - '0';
        else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
        else continue;

        for (int i = 3; i >= 0; i--) {
            bits.push_back((v >> i) & 1);
        }
    }
    return bits;
}

// ================= BMP =================

// Offset dos pixels (bytes 10–13)
uint32_t getPixelOffset(const std::vector<uint8_t>& bmp) {
    return bmp[10]
         | (bmp[11] << 8)
         | (bmp[12] << 16)
         | (bmp[13] << 24);
}

// ================= MAIN =================

int main() {
    int x;
    std::string keyHex;
    std::string inputPath;

    std::cout << "Tamanho da chave (bits): ";
    std::cin >> x;

    std::cout << "Chave hexadecimal: ";
    std::cin >> keyHex;

    std::cout << "Caminho do BMP: ";
    std::cin >> inputPath;

    std::vector<bool> keyBits = hexToBits(keyHex);
    if ((int)keyBits.size() != x) {
        std::cerr << "Erro: tamanho da chave invalido.\n";
        return 1;
    }

    // Ler BMP
    std::ifstream in(inputPath, std::ios::binary);
    if (!in) {
        std::cerr << "Erro ao abrir BMP.\n";
        return 1;
    }

    std::vector<uint8_t> bmp(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>()
    );
    in.close();

    // Validar BMP simples
    if (bmp[0] != 'B' || bmp[1] != 'M') {
        std::cerr << "Arquivo nao parece ser BMP valido.\n";
        return 1;
    }

    uint32_t pixelOffset = getPixelOffset(bmp);

    std::vector<uint8_t> header(bmp.begin(), bmp.begin() + pixelOffset);
    std::vector<uint8_t> pixels(bmp.begin() + pixelOffset, bmp.end());

    // Converter pixels para bits
    std::vector<bool> bits;
    for (uint8_t b : pixels) {
        byteToBits(b, bits);
    }

    // ===== CIFRAGEM BIT A BIT =====
    size_t totalBits = bits.size();
    size_t numBlocks = (totalBits + x - 1) / x;

    for (size_t n = 1; n <= numBlocks; n++) {
        size_t start = (n - 1) * x;
        size_t end = std::min(start + x, totalBits);

        for (size_t i = start; i < end; i++) {
            size_t pos = i - start;

            if (pos % n == 0) {
                size_t y = pos % x;
                bits[i] = bits[i] ^ keyBits[y];
            } else {
                bits[i] = bits[i] ^ keyBits[pos];
            }
        }
    }

    // Reconstruir pixels
    std::vector<uint8_t> encryptedPixels = bitsToBytes(bits);

    // Reconstruir BMP
    std::vector<uint8_t> result;
    result.reserve(header.size() + encryptedPixels.size());
    result.insert(result.end(), header.begin(), header.end());
    result.insert(result.end(), encryptedPixels.begin(), encryptedPixels.end());

    // Salvar
    std::ofstream out("encrypted.bmp", std::ios::binary);
    out.write(reinterpret_cast<const char*>(result.data()), result.size());
    out.close();

    std::cout << "BMP cifrado gerado: encrypted.bmp\n";
    return 0;
}

