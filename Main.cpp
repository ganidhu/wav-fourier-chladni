#include <cstdint>
#include <iostream>
#include <vector>
#include <complex>
#include <cmath>
#include <fstream>
#include <stdexcept>
using namespace std;

struct WAV_HEADER{
    // Riff
    uint8_t chunkID[4];
    uint32_t chunkSize;
    uint8_t format[4];
    // FMT
    uint8_t subchunk1ID[4];
    uint32_t subchunk1Size;
    uint16_t audioFormat;
    uint16_t numChannels;
    uint32_t samepleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bitsPerSample;
    // Data
    uint8_t subchunk2ID[4];
    uint32_t subchunk2Size;
};

vector<complex<double>> convertWavDataToComplexVector(vector<int16_t> d){
    vector<complex<double>> output;
    for(int16_t i : d){
        output.push_back(complex<double>(i,0));
    }
    return output;
}

vector<complex<double>> getDataFromWav(const std::string &file_path){
    ifstream wav(file_path, ios::binary);
    if(!wav.is_open()){
        throw runtime_error("File could not be opened");
    }
    wav.seekg(0, ios::end);
    streamoff fileSize = wav.tellg();
    wav.seekg(0, ios::beg);

    char riffId[4] = {};
    uint32_t riffSize = 0;
    char waveId[4] = {};
    wav.read(riffId, 4);
    wav.read(reinterpret_cast<char*>(&riffSize), 4);
    wav.read(waveId, 4);
    if(!wav || string(riffId, 4) != "RIFF" || string(waveId, 4) != "WAVE"){
        throw runtime_error("Not a RIFF/WAVE file");
    }

    uint16_t audioFormat = 0;
    uint16_t numChannels = 0;
    uint16_t bitsPerSample = 0;
    vector<int16_t> data;

    while(wav){
        char chunkId[4] = {};
        uint32_t chunkSize = 0;
        wav.read(chunkId, 4);
        wav.read(reinterpret_cast<char*>(&chunkSize), 4);
        if(!wav){
            break;
        }
        string id(chunkId, 4);
        streampos chunkStart = wav.tellg();

        if(id == "fmt "){
            wav.read(reinterpret_cast<char*>(&audioFormat), 2);
            wav.read(reinterpret_cast<char*>(&numChannels), 2);
            wav.seekg(8, ios::cur); // sample rate and byte rate
            wav.seekg(2, ios::cur); // block align
            wav.read(reinterpret_cast<char*>(&bitsPerSample), 2);
        }else if(id == "data"){
            if(audioFormat != 1 || bitsPerSample != 16){
                throw runtime_error("Only 16-bit PCM WAV is supported");
            }
            streamoff remaining = fileSize - chunkStart;
            if(static_cast<streamoff>(chunkSize) > remaining){
                throw runtime_error("WAV data chunk is truncated");
            }
            size_t sampleCount = chunkSize / 2;
            size_t bytesToRead = sampleCount * sizeof(int16_t);
            data.resize(sampleCount);
            wav.read(reinterpret_cast<char*>(data.data()), static_cast<streamsize>(bytesToRead));
            if(wav.gcount() != static_cast<streamsize>(bytesToRead)){
                throw runtime_error("WAV data chunk is truncated");
            }
        }

        // Chunks are word-aligned and may appear in any order; LIST metadata
        // before data must be skipped rather than interpreted as samples.
        wav.clear();
        wav.seekg(chunkStart + static_cast<streamoff>(chunkSize + (chunkSize & 1)));
    }

    if(data.empty()){
        throw runtime_error("No PCM data chunk found");
    }

    // Analyze the first channel when given multi-channel PCM.
    if(numChannels > 1){
        vector<int16_t> mono;
        mono.reserve(data.size() / numChannels);
        for(size_t i = 0; i + numChannels <= data.size(); i += numChannels){
            mono.push_back(data[i]);
        }
        data = move(mono);
    }

    return convertWavDataToComplexVector(data);
}

void dft(vector<complex<double>> signal,vector<complex<double>>& output){
    for(int k = 0; k < signal.size(); k++){
        complex<double> ans(0,0);
        for(int t = 0; t < signal.size(); t++){
            double angle = (-2 * M_PI * t * k) / signal.size(); 	
            ans += signal[t] * exp(complex<double>(0,angle));
        }
        output.push_back(ans);
    }
}

constexpr int findNextPowerOfTwo(int N){
    N--;
    N |= N >> 1;
    N |= N >> 2;
    N |= N >> 4;
    N |= N >> 8;
    N |= N >> 16;
    N++;
    return N;
}

constexpr bool isPowerOfTwo(int N){
    return (N & (N-1)) == 0;
}

// Ensure that signal length is a power of two
void transformSignal(vector<complex<double>>& signal){
    int diff = isPowerOfTwo(signal.size()) ? 0 : findNextPowerOfTwo(signal.size()) - signal.size();
    if(diff == 0) {
        return;
    }else{
        for(int i = 0; i < diff; i++){
            signal.push_back(0);	
        }
    }
}

void fft(vector<complex<double>>& signal){
   transformSignal(signal);
   int N = signal.size();

   if(N == 1) return; // Base case
    
   vector<complex<double>> even(N/2), odd(N/2); 
   for(int i = 0; 2 * i < N; i++){
       even[i] = signal[2*i];
       odd[i] = signal[2*i+1];
   }

   fft(even);
   fft(odd);

   double angle = 2 * M_PI / N;
   complex<double> w_n(cos(angle),sin(angle));
   complex<double> w(1);
   for(int i = 0; 2 * i < N; i++){
        signal[i] = even[i] + w * odd[i];
        signal[i + N/2] = even[i] - w * odd[i];
        w *= w_n;
   } 
}

void plotOutputData(){
    cout << "Wrote coords.csv. Run plotter.py explicitly if you want plots." << endl;
}

void writeDataToCSVFile(const vector<complex<double>>& out, const string fileName = "coords.csv"){
    ofstream outFile(fileName);

    outFile << "x,y" << "\n";

    for(complex<double> i : out){
        outFile << i.real() << "," << i.imag() << "\n";
    }

    outFile.close();

    plotOutputData();
}

int main(int argc,const char** argv){
    cin.tie(0);
    try{
        vector<complex<double>> output = getDataFromWav("humb.wav");
        fft(output);
        writeDataToCSVFile(output);
    }catch(const exception& error){
        cerr << "Error: " << error.what() << endl;
        return 1;
    }

    return 0;
}
