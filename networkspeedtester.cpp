#include <iostream>
#include <string>
#include <chrono>
#include <curl/curl.h>
#include <cstring>
#include <algorithm>

class NetworkSpeedTester{
    private:
    std::string testUrl;
    size_t totalBytesDownloaded;
    size_t totalBytesUploaded;
    std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
    static size_t ReadCallBack(void* ptr,size_t size,size_t nmemb,std::string* data){
        size_t totalSize= size* nmemb;
        if(data->empty()) return 0;
        size_t copySize=std::min(totalSize,data->size());
        memcpy(ptr,data->c_str(),copySize);
        data->erase(0,copySize);
        return copySize;

    }

    static size_t WriteCallBack(void* contents,size_t size,size_t nmemb,void* userp){
        size_t totalSize= size* nmemb;
        NetworkSpeedTester* tester= (NetworkSpeedTester*)userp;
        tester->totalBytesDownloaded+=totalSize;
        return totalSize;
    }
    
    // Upload için sessiz callback - response'u yok say
    static size_t DummyWriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        return size * nmemb;  // Veriyi al ama hiçbir şey yapma
    }
    public:
    NetworkSpeedTester(std::string url="https://speed.cloudflare.com/__down?bytes=10485760");

    double testDownloadSpeed(){
            CURL* curl= curl_easy_init();
            if(!curl){
                std::cout<<"curl başlatılamadı"<<std::endl;
                return -1.0;
            }
            curl_easy_setopt(curl,CURLOPT_URL,testUrl.c_str());
            curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,WriteCallBack);
            curl_easy_setopt(curl,CURLOPT_WRITEDATA,this);

            totalBytesDownloaded=0;
            startTime=std::chrono::high_resolution_clock::now();
            CURLcode res=curl_easy_perform(curl);
            curl_easy_cleanup(curl);
            
            auto endTime= std::chrono::high_resolution_clock::now();
            auto duration= endTime-startTime;

            double seconds= duration.count()/1000000000.0;

            double megabits=(totalBytesDownloaded * 8.0)/(1024.0*1024.0);

            double speed=megabits/seconds;

            std::cout<<"indirilen "<<totalBytesDownloaded<<"bytes"<<std::endl;
            std::cout<<"süre: "<<seconds<<"saniye"<<std::endl;

            return speed;
    }

    double testPing(){
        CURL* curl=curl_easy_init();
        if(!curl){
            std::cout<<"curl başlatilamadi(ping)"<<std::endl;
            return -1.0;
        }
        curl_easy_setopt(curl,CURLOPT_URL,"http://1.1.1.1:80");
        curl_easy_setopt(curl,CURLOPT_CONNECT_ONLY,1L);
        curl_easy_setopt(curl,CURLOPT_TIMEOUT,10L);

        auto start= std::chrono::high_resolution_clock::now();
        CURLcode res= curl_easy_perform(curl);
        auto end = std::chrono::high_resolution_clock::now();

        curl_easy_cleanup(curl);

        if(res!=CURLE_OK){
            std::cout<<"ping hatasi"<<std::endl;
            return -1.0;
        }

        auto duration= end-start;
        return duration.count()/1000000.0;

    }

    double testUploadSpeed(){
        CURL* curl= curl_easy_init();
        if(!curl){
            std::cout<<"curl baslatilamadi(upload)"<<std::endl;
            return -1.0;
        }
        std::string uploadData(10*1024*1024,'A');
        std::string originalData=uploadData;

        curl_easy_setopt(curl,CURLOPT_URL,"https://speed.cloudflare.com/__up");
        curl_easy_setopt(curl,CURLOPT_POST,1L);
        curl_easy_setopt(curl,CURLOPT_READFUNCTION,ReadCallBack);
        curl_easy_setopt(curl,CURLOPT_READDATA,&uploadData);
        curl_easy_setopt(curl,CURLOPT_POSTFIELDSIZE,originalData.size());
        curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,DummyWriteCallback);
        curl_easy_setopt(curl,CURLOPT_WRITEDATA,nullptr);

        totalBytesUploaded=0;
        auto startTime=std::chrono::high_resolution_clock::now();
        CURLcode res=curl_easy_perform(curl);
        auto endTime= std::chrono::high_resolution_clock::now();

        curl_easy_cleanup(curl);

        if(res!= CURLE_OK){
            std::cout<<"error for curle_ok?"<<std::endl;
            return -1.0;
        }
        auto duration= endTime-startTime;
        double seconds=duration.count()/1000000000.0;
        double megabits=(originalData.size()*8.0)/(1024.0*1024.0);
        double speed= megabits/seconds;

        std::cout<<"uploaded: "<<originalData.size()<<"bytes"<<std::endl;
        std::cout<<"upload time: "<<seconds<<" seconds"<<std::endl;

        return speed;

    }

};

NetworkSpeedTester::NetworkSpeedTester(std::string url){
    testUrl=url;
    totalBytesDownloaded=0;
    totalBytesUploaded=0;


}

int main(){
    NetworkSpeedTester tester;
    double downspeed=0;
    double upspeed=0;
    double ping=0;
    for(int i=0;i<5;i++){
        downspeed+=tester.testDownloadSpeed();
    }
    downspeed=downspeed/5.0;

    for(int i=0;i<5;i++){
        upspeed+=tester.testUploadSpeed();
    }
    upspeed=upspeed/5.0;


    ping=tester.testPing();
    std::cout<<"download speed: "<<downspeed<<"mbps"<<std::endl;
    std::cout<<"upload speed "<<upspeed<<"mbps"<<std::endl;
    std::cout<<"ping "<<ping<<"ms"<<std::endl;
    return 0;
}