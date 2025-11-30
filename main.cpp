#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>

using namespace std;
using Clock = chrono::high_resolution_clock;

struct Leitura {
    string timestamp;
    string sensor;
    string local;
    float valor;
    string linhaOriginal;
};

int toInt(const string& s) {
    try {
        return stoi(s);
    } catch (...) {
        return -1;
    }
}

float toFloat(const string& s) {
    try {
        return stof(s);
    } catch (...) {
        return -1.0f;
    }
}

bool validaData(const string& ts) {
    if (ts.size() != 19) return false;

    if (ts[4] != '-' || ts[7] != '-' || ts[10] != 'T'
        || ts[13] != ':' || ts[16] != ':')
        return false;

    int ano = toInt(ts.substr(0,4));
    int mes = toInt(ts.substr(5,2));
    int dia = toInt(ts.substr(8,2));
    int h   = toInt(ts.substr(11,2));
    int m   = toInt(ts.substr(14,2));
    int s   = toInt(ts.substr(17,2));

    if (ano < 2000 || ano > 2025) return false;
    if (mes < 1 || mes > 12) return false;
    if (dia < 1 || dia > 31) return false;
    if (h < 0 || h > 23) return false;
    if (m < 0 || m > 59) return false;
    if (s < 0 || s > 59) return false;

    return true;
}

vector<Leitura> ler_e_filtrar(const string& nome) {
    ifstream arq(nome);
    vector<Leitura> v;

    if (!arq.is_open()) {
        cerr << "Erro ao abrir arquivo " << nome << endl;
        return v;
    }

    string linha;
    while (getline(arq, linha)) {
        if (linha.empty()) continue;

        size_t p1 = linha.find(';');
        if (p1 == string::npos) continue;
        size_t p2 = linha.find(';', p1+1);
        if (p2 == string::npos) continue;
        size_t p3 = linha.find(';', p2+1);
        if (p3 == string::npos) continue;

        string ts = linha.substr(0, p1);
        string sensor = linha.substr(p1+1, p2-p1-1);
        string local  = linha.substr(p2+1, p3-p2-1);
        string valS   = linha.substr(p3+1);

        if (!validaData(ts)) continue;

        float val = toFloat(valS);
        if (val < 0 || val > 100) continue;

        Leitura L;
        L.timestamp = ts;
        L.sensor = sensor;
        L.local = local;
        L.valor = val;
        L.linhaOriginal = linha;

        v.push_back(L);
    }

    return v;
}

// Bubble odd-even 
void bubbleSort(vector<Leitura>& v) {
    int n = v.size();
    bool trocou = true;

    while (trocou) {
        trocou = false;

        for (int i = 0; i+1 < n; i += 2) {
            if (v[i].valor > v[i+1].valor) {
                swap(v[i], v[i+1]);
                trocou = true;
            }
        }
        for (int i = 1; i+1 < n; i += 2) {
            if (v[i].valor > v[i+1].valor) {
                swap(v[i], v[i+1]);
                trocou = true;
            }
        }
    }
}

// Insertion sort
void insertionSort(vector<Leitura>& v) {
    int n = v.size();

    for (int i = 1; i < n; i++) {
        Leitura atual = v[i];
        int j = i - 1;

        while (j >= 0 && v[j].valor > atual.valor) {
            v[j+1] = v[j];
            j--;
        }
        v[j+1] = atual;
    }
}

// Selection sort
void selectionSort(vector<Leitura>& v) {
    int n = v.size();

    for (int i = 0; i < n-1; i++) {
        int menor = i;

        for (int j = i+1; j < n; j++)
            if (v[j].valor < v[menor].valor)
                menor = j;

        if (menor != i)
            swap(v[i], v[menor]);
    }
}

// Merge sort
void mergeInter(vector<Leitura>& v, const vector<Leitura>& a, const vector<Leitura>& b) {
    int i = 0, j = 0, k = 0;

    while (i < a.size() && j < b.size()) {
        if (a[i].valor <= b[j].valor)
            v[k++] = a[i++];
        else
            v[k++] = b[j++];
    }

    while (i < a.size()) v[k++] = a[i++];
    while (j < b.size()) v[k++] = b[j++];
}

void mergeSortRec(vector<Leitura>& v) {
    int n = v.size();
    if (n < 2) return;

    int m = n/2;
    vector<Leitura> esq(m), dir(n-m);

    for (int i = 0; i < m; i++) esq[i] = v[i];
    for (int i = 0; i < n-m; i++) dir[i] = v[m+i];

    mergeSortRec(esq);
    mergeSortRec(dir);
    mergeInter(v, esq, dir);
}

void mergeSort(vector<Leitura>& v) {
    mergeSortRec(v);
}

double medirTempo(void (*sortFunc)(vector<Leitura>&), vector<Leitura> v) {
    auto ini = Clock::now();
    sortFunc(v);
    auto fim = Clock::now();
    return chrono::duration<double>(fim - ini).count();
}

void gerarRelatorio(const string& nome, const vector<Leitura>& original) {
    ofstream out(nome);
    if (!out.is_open()) {
        cerr << "Erro ao criar relatório"<< endl;
        return;
    }

    struct Alg { string nome; void (*fn)(vector<Leitura>&); };
    vector<Alg> algs = {
        {"Bubble Sort", bubbleSort},
        {"Selection Sort", selectionSort},
        {"Insertion Sort", insertionSort},
        {"Merge Sort", mergeSort}
    };

    for (int i = 0; i < (int)algs.size(); i++) {
    Alg& a = algs[i];  

    out << "Algoritmo: " << a.nome << endl;

    vector<Leitura> copia = original;

    double tempo = medirTempo(a.fn, copia);
    out << "Tempo: " << tempo << " segundos" << endl;

    
    mergeSort(copia); 

    out << "15 maiores picos (linhas originais):" << endl;

    int cont = 0;
    for (int j = (int)copia.size()-1; j >= 0 && cont < 15; j--, cont++)
        out << copia[j].linhaOriginal << endl;

    out << endl;
}

}

int main() {
    string arquivo = "tensao_100k_versao_13.txt";
    string rel = "relatorio_vibracao.txt";

    cout << "Lendo arquivo..."<< endl;
    vector<Leitura> validos = ler_e_filtrar(arquivo);

    cout << "Total de válidos: " << validos.size() << endl;
    if (validos.empty()) {
        cout << "Nenhuma linha válida."<< endl;
        return 0;
    }

    cout << "Gerando relatório..." << endl;
    gerarRelatorio(rel, validos);

    cout << "Relatório gerado com sucesso!"<< endl;
    return 0;
}
