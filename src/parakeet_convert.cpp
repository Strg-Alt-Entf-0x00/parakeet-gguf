#include <parakeet/source_inspector.hpp>

#include <iostream>
#include <string>
#include <filesystem>
#include <parakeet/converter.hpp>

namespace {

const char* kind_name(parakeet::SourceKind kind) {
    switch (kind) {
    case parakeet::SourceKind::missing:
        return "missing";
    case parakeet::SourceKind::unsafe_serialized_checkpoint:
        return "unsafe serialized checkpoint";
    case parakeet::SourceKind::safetensors_candidate:
        return "Safetensors candidate";
    case parakeet::SourceKind::existing_gguf:
        return "existing GGUF";
    case parakeet::SourceKind::unsupported:
        return "unsupported source";
    }
    return "unknown";
}

} // namespace

int main(int argc, char** argv) {
    if (argc>=2 && std::string(argv[1])=="inspect") {
        if(argc!=3){
            std::cerr<<"Usage: parakeet-convert inspect <local-source-path>\n";
            return 2;
        }
        const auto inspection=parakeet::inspect_source(argv[2]);
        std::cout<<kind_name(inspection.kind)<<": "<<inspection.message<<'\n';
        if(inspection.kind==parakeet::SourceKind::existing_gguf)return 0;
        return inspection.kind==parakeet::SourceKind::missing?2:1;
    }
    if(argc>=2 && std::string(argv[1])=="convert"){
        if(argc<4){std::cerr<<"Usage: parakeet-convert convert <source.nemo> <output.gguf> [--profile q8_0] [--overwrite]\n";return 2;}
        parakeet::ConversionOptions opt;
        for(int i=4;i<argc;++i){
            std::string a=argv[i];
            if(a=="--overwrite")opt.overwrite=true;
            else if(a=="--profile"&&i+1<argc&&std::string(argv[++i])=="q8_0"){}
            else {std::cerr<<"Unknown or unsupported option: "<<a<<"\n";return 2;}
        }
        try{auto r=parakeet::convert_nemo(argv[2],argv[3],opt);std::cout<<"GGUF ready: "<<r.output<<" ("<<r.size<<" bytes, sha256 "<<r.sha256<<")\n";return 0;}
        catch(const std::exception&e){std::cerr<<"parakeet-convert: "<<e.what()<<'\n';return 1;}
    }
    if(argc<2){
        std::cerr<<"Usage:\n"
                 "  parakeet-convert inspect <local-source-path>\n"
                 "  parakeet-convert convert <source.nemo> <output.gguf> [--profile q8_0] [--overwrite]\n";
        return 2;
    }
    std::cerr<<"Unknown command\n";return 2;
}
