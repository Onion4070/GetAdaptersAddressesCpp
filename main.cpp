// See Microsoft document for details of GetAdaptersAddresses function:
// https://learn.microsoft.com/ja-jp/windows/win32/api/iphlpapi/nf-iphlpapi-getadaptersaddresses

#include <iostream>
#include <string>
#include <winsock2.h>
#include <iphlpapi.h>
#include <Windows.h>
#include <iomanip>

#define WORKING_BUFFER_SIZE 15000
#define MAX_TRIES 3

#define MALLOC(x) HeapAlloc(GetProcessHeap(), 0, (x))
#define FREE(x) HeapFree(GetProcessHeap(), 0, (x))

static std::string WideToUtf8(const wchar_t* wstr) {
    if (!wstr) return std::string();
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
    std::string utf8(size - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr, -1, &utf8[0], size - 1, nullptr, nullptr);
    return utf8;
}


int main(int argc, const char* argv[]) {
    /* Declare and initialize variables */

    DWORD dwRetVal = 0;
    unsigned int i = 0;

    // Set the flags to pass to GetAdaptersAddresses
    ULONG flags = GAA_FLAG_INCLUDE_PREFIX;

    ULONG family = AF_UNSPEC;  // Both IPv4 and IPv6
    // ULONG family = AF_INET;    // IPv4
    // ULONG family = AF_INET6;   // IPv6

    LPVOID lpMsgBuf = nullptr;

    PIP_ADAPTER_ADDRESSES pAddresses = nullptr;
    ULONG outBufLen = 0;
    ULONG Iterations = 0;

    PIP_ADAPTER_ADDRESSES pCurrAddresses = nullptr;
    PIP_ADAPTER_UNICAST_ADDRESS pUnicast = nullptr;
    PIP_ADAPTER_ANYCAST_ADDRESS pAnycast = nullptr;
    PIP_ADAPTER_MULTICAST_ADDRESS pMulticast = nullptr;
    PIP_ADAPTER_DNS_SERVER_ADDRESS pDnsServer = nullptr;
    IP_ADAPTER_PREFIX* pPrefix = nullptr;

    // コンソールの出力コードページをUTF-8に設定
    SetConsoleOutputCP(CP_UTF8);

    if (argc > 2) {
        std::cerr << "Usage: main.exe [family]\n";
        std::cerr << "       main.exe 4 (for IPv4)\n";
        std::cerr << "       main.exe 6 (for IPv6)\n";
        std::cerr << "       main.exe A (for both IPv4 and IPv6)\n";
        exit(1);
    }
    if (argc == 2) {
        if (atoi(argv[1]) == 4) family = AF_INET;
        if (atoi(argv[1]) == 6) family = AF_INET6;
    }

    std::cout << "Calling GetAdaptersAddresses function with family = ";
    if (family == AF_INET)   std::cout << "AF_INET (IPv4)" << "\n\n";
    if (family == AF_INET6)  std::cout << "AF_INET6 (IPv6)" << "\n\n";
    if (family == AF_UNSPEC) std::cout << "AF_UNSPEC (Both)" << "\n\n";

    // Allocate a 15 KB buffer to start with.
    outBufLen = WORKING_BUFFER_SIZE;

    do {
        pAddresses = (IP_ADAPTER_ADDRESSES*)MALLOC(outBufLen);
        if (pAddresses == nullptr) {
            std::cerr << "Memory allocation failed for IP_ADAPTER_ADDRESSES struct" << "\n";
            exit(1);
        }

        dwRetVal = GetAdaptersAddresses(family, flags, nullptr, pAddresses, &outBufLen);

        if (dwRetVal == ERROR_BUFFER_OVERFLOW) {
            FREE(pAddresses);
            pAddresses = nullptr;
        }
        else {
            break;
        }

        Iterations++;
    } while ((dwRetVal == ERROR_BUFFER_OVERFLOW) && (Iterations < MAX_TRIES));

    if (dwRetVal == NO_ERROR) {
        // If successful, output some information from the data we received
        pCurrAddresses = pAddresses;
        while (pCurrAddresses) {
            std::cout << "\tLength of the IP_ADAPTER_ADDRESSES struct: " << pCurrAddresses->Length << "\n";
            std::cout << "\tIfIndex (IPv4 interface): " << pCurrAddresses->IfIndex << "\n";
            std::cout << "\tAdapter name: " << pCurrAddresses->AdapterName << "\n";

            pUnicast = pCurrAddresses->FirstUnicastAddress;
            if (pUnicast != nullptr) {
                for (i = 0; pUnicast != nullptr; i++) pUnicast = pUnicast->Next;
                std::cout << "\tNumber of Unicast Addresses: " << i << "\n";
            }
            else {
                std::cout << "\tNo Unicast Addresses\n";
            }

            pAnycast = pCurrAddresses->FirstAnycastAddress;
            if (pAnycast) {
                for (i = 0; pAnycast != nullptr; i++) pAnycast = pAnycast->Next;
                std::cout << "\tNumber of Anycast Addresses: " << i << "\n";
            }
            else {
                std::cout << "\tNo Anycast Addresses\n";
            }

            pMulticast = pCurrAddresses->FirstMulticastAddress;
            if (pMulticast) {
                for (i = 0; pMulticast != nullptr; i++) pMulticast = pMulticast->Next;
                std::cout << "\tNumber of Multicast Addresses: " << i << "\n";
            }
            else {
                std::cout << "\tNo Multicast Addresses\n";
            }

            pDnsServer = pCurrAddresses->FirstDnsServerAddress;
            if (pDnsServer) {
                for (i = 0; pDnsServer != nullptr; i++) pDnsServer = pDnsServer->Next;
                std::cout << "\tNumber of DNS Server Addresses: " << i << "\n";
            }
            else {
                std::cout << "\tNo DNS Server Addresses\n";
            }

            // wchar_t* は正しく表示されないのでUTF-8に変換して表示
			std::cout << "\tDNS Suffix: "    << WideToUtf8(pCurrAddresses->DnsSuffix)    << "\n";
			std::cout << "\tDescription: "   << WideToUtf8(pCurrAddresses->Description)  << "\n";
			std::cout << "\tFriendly name: " << WideToUtf8(pCurrAddresses->FriendlyName) << "\n";

            if (pCurrAddresses->PhysicalAddressLength != 0) {
                std::cout << "\tPhysical address: ";

                // 書式設定: 16進数 0埋め 幅2
				std::cout << std::hex << std::setfill('0');

                for (i = 0; i < (int)pCurrAddresses->PhysicalAddressLength; i++) {
                    if (i == (pCurrAddresses->PhysicalAddressLength -1)) 
						std::cout << std::setw(2) << (int)pCurrAddresses->PhysicalAddress[i] << "\n";
                    else 
						std::cout << std::setw(2) << (int)pCurrAddresses->PhysicalAddress[i] << "-";
                }
				// 書式設定を元に戻す
                std::cout << std::dec << std::setfill(' ');
            }

			std::cout << "\tFlags: " << pCurrAddresses->Flags << "\n";
			std::cout << "\tMtu: " << pCurrAddresses->Mtu << "\n";
			std::cout << "\tIfType: " << pCurrAddresses->IfType << "\n";
			std::cout << "\tOperStatus: " << pCurrAddresses->OperStatus << "\n";
			std::cout << "\tIpv6IfIndex (IPv6 interface): " << pCurrAddresses->Ipv6IfIndex << "\n";
            std::cout << "\tZoneIndices (hex): ";

            for (i = 0; i < 16; i++) {
                std::cout << std::hex << std::setfill('0') << pCurrAddresses->ZoneIndices[i] << " ";
            }
			// 書式設定を元に戻す
			std::cout << std::dec << std::setfill(' ') << "\n";

			std::cout << "\tTransmit link speed: " << pCurrAddresses->TransmitLinkSpeed << "\n";
			std::cout << "\tReceive link speed: " << pCurrAddresses->ReceiveLinkSpeed << "\n";

            pPrefix = pCurrAddresses->FirstPrefix;
            if (pPrefix) {
                for (i = 0; pPrefix != nullptr; i++) {
                    pPrefix = pPrefix->Next;
                }
                std::cout << "\tNumber of IP Adapter Prefix entries: " << i << "\n";
            }
            else {
                std::cout << "\tNumber of IP Adapter Prefix entries: 0\n";
            }

            std::cout << "\n";
            pCurrAddresses = pCurrAddresses->Next;
        }
    }
    else {
		std::cout << "Call to GetAdaptersAddresses failed with error: " << dwRetVal << "\n";
        if (dwRetVal == ERROR_NO_DATA)
            std::cout << "\tNo addresses were found for thr requested parameters\n";
        else {
            if (FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
                    nullptr, dwRetVal, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                    // default language
                    (LPTSTR)&lpMsgBuf, 0, nullptr)) {
				std::cout << "\tError: " << lpMsgBuf << "\n";
                LocalFree(lpMsgBuf);
                if (pAddresses) {
                    FREE(pAddresses);
                }
                exit(1);
            }
        }
    }

    if (pAddresses) {
        FREE(pAddresses);
    }

    return 0;
}