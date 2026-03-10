#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <chrono>

//
// TEMPLATE (requirement)
//
template<typename T>
void printPair(const T& p){
    std::cout<<p.first<<" "<<p.second<<"\n";
}

//
// TOKENIZER
//
class Tokenizer{
public:
    static std::string clean(const std::string& w){
        std::string r=w;
        std::transform(r.begin(),r.end(),r.begin(),
            [](unsigned char c){return std::tolower(c);});
        r.erase(std::remove_if(r.begin(),r.end(),
            [](unsigned char c){return !std::isalnum(c);}),
            r.end());
        return r;
    }
};

//
// WORD INDEX
//
class WordIndex{
private:
    std::unordered_map<std::string,int> freq;
public:
    void addWord(const std::string& w){
        if(!w.empty()) freq[w]++;
    }

    int getCount(const std::string& w) const{
        auto it=freq.find(w);
        if(it!=freq.end()) return it->second;
        return 0;
    }

    std::vector<std::pair<std::string,int>> topK(int k) const{
        std::vector<std::pair<std::string,int>> v(freq.begin(),freq.end());
        std::sort(v.begin(),v.end(),
            [](const auto&a,const auto&b){return a.second>b.second;});
        if(k<v.size()) v.resize(k);
        return v;
    }
};

//
// BUFFERED FILE READER (core requirement)
//
class BufferedFileReader{
private:
    std::ifstream file;
    std::vector<char> buffer;
    std::string leftover;

public:
    BufferedFileReader(const std::string& path,size_t kb){
        file.open(path);
        if(!file.is_open()) throw std::runtime_error("File open failed");
        buffer.resize(kb*1024);
    }

    bool readChunk(std::string& out){
        if(!file.good()) return false;

        file.read(buffer.data(),buffer.size());
        std::streamsize n=file.gcount();
        if(n<=0) return false;

        out=leftover+std::string(buffer.data(),n);
        leftover.clear();

        int i=out.size()-1;
        while(i>=0 && std::isalnum(out[i])) i--;

        if(i!=(int)out.size()-1){
            leftover=out.substr(i+1);
            out=out.substr(0,i+1);
        }

        return true;
    }
};

//
// VERSION MANAGER
//
class VersionManager{
private:
    std::unordered_map<std::string,WordIndex> versions;
public:
    void addVersion(const std::string& name,const WordIndex& idx){
        versions[name]=idx;
    }

    const WordIndex& get(const std::string& name) const{
        auto it=versions.find(name);
        if(it==versions.end()) throw std::runtime_error("Version not found");
        return it->second;
    }
};

//
// QUERY PROCESSOR (abstract)
//
class QueryProcessor{
public:
    virtual void execute(const VersionManager& vm)=0;
    virtual ~QueryProcessor(){}
};

//
// WORD QUERY
//
class WordQuery:public QueryProcessor{
private:
    std::string version;
    std::string word;

public:
    WordQuery(std::string v,std::string w):version(v),word(w){}

    void execute(const VersionManager& vm) override{
    std::string w = Tokenizer::clean(word);
    int c = vm.get(version).getCount(w);

    std::cout << "Version: " << version << "\n";
    std::cout << "Word " << w << " count " << c << "\n";
}
};

//
// TOP-K QUERY
//
class TopKQuery:public QueryProcessor{
private:
    std::string version;
    int k;

public:
    TopKQuery(std::string v,int k):version(v),k(k){}

    void execute(const VersionManager& vm) override{
        auto vec=vm.get(version).topK(k);
        std::cout << "Version: " << version << "\n";
        for(const auto&p:vec) printPair(p);
    }
};

//
// DIFF QUERY
//
class DiffQuery:public QueryProcessor{
private:
    std::string v1,v2,word;

public:
    DiffQuery(std::string a,std::string b,std::string w):v1(a),v2(b),word(w){}

    void execute(const VersionManager& vm) override{
        std::string w=Tokenizer::clean(word);
        int c1=vm.get(v1).getCount(w);
        int c2=vm.get(v2).getCount(w);
        std::cout << "Version1: " << v1 << "\n";
        std::cout << "Version2: " << v2 << "\n";
        std::cout << "Difference " << (c2 - c1) << "\n";
    }
};

//
// BUILD INDEX FROM FILE
//
WordIndex buildIndex(const std::string& path,int bufferKB){
    BufferedFileReader reader(path,bufferKB);
    WordIndex index;
    std::string chunk;

    while(reader.readChunk(chunk)){
        std::string word;
        for(char c:chunk){
            if(std::isalnum(c)) word.push_back(c);
            else{
                index.addWord(Tokenizer::clean(word));
                word.clear();
            }
        }
        index.addWord(Tokenizer::clean(word));
    }

    return index;
}

//
// MAIN
//
int main(int argc,char* argv[]){
try{
    std::string file,file1,file2,version,version1,version2,query,word;
    int bufferKB=512,topK=0;

    for(int i=1;i<argc;i++){
        std::string a=argv[i];
        if(a=="--file") file=argv[++i];
        else if(a=="--file1") file1=argv[++i];
        else if(a=="--file2") file2=argv[++i];
        else if(a=="--version") version=argv[++i];
        else if(a=="--version1") version1=argv[++i];
        else if(a=="--version2") version2=argv[++i];
        else if(a=="--query") query=argv[++i];
        else if(a=="--word") word=argv[++i];
        else if(a=="--top") topK=std::stoi(argv[++i]);
        else if(a=="--buffer") bufferKB=std::stoi(argv[++i]);
    }

    if(bufferKB<256 || bufferKB>1024)
        throw std::runtime_error("Invalid buffer size");

    auto start=std::chrono::high_resolution_clock::now();

    VersionManager vm;

    if(!file.empty()){
        WordIndex idx=buildIndex(file,bufferKB);
        vm.addVersion(version,idx);
    }

    if(!file1.empty()){
        WordIndex idx1=buildIndex(file1,bufferKB);
        vm.addVersion(version1,idx1);
    }

    if(!file2.empty()){
        WordIndex idx2=buildIndex(file2,bufferKB);
        vm.addVersion(version2,idx2);
    }

    QueryProcessor* qp=nullptr;

    if(query=="word")
        qp=new WordQuery(version,word);
    else if(query=="top")
        qp=new TopKQuery(version,topK);
    else if(query=="diff")
        qp=new DiffQuery(version1,version2,word);
    else
        throw std::runtime_error("Unknown query");

    qp->execute(vm);

    delete qp;

    auto end=std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed=end-start;

    std::cout<<"Buffer "<<bufferKB<<" KB\n";
    std::cout<<"Execution time "<<elapsed.count()<<" s\n";
}
catch(const std::exception& e){
    std::cout<<"Error: "<<e.what()<<"\n";
}
}