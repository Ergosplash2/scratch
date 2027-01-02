/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"

#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"

#include "ns3/ssid.h"
#include "ns3/yans-wifi-helper.h"

#include "ns3/flow-monitor-module.h"
#include "ns3/netanim-module.h"

// its only adhoc, one ap and one or so sta, need to check if i could just have a router 
//instead of a node? and if i could generate traffic for the other nodes, and if i could easily 
//focus on one node based on adrs, to monitor it on every of those analyse stuff (flowmonitor...)

// also should the monitored sta have trafic thats specific or just be a client in server 
//client? maybe ig, check some complex vids or idk



//day2: added the loop to have active crowd, output files are nwifi variable
//althought its an artificial scenario not much complexity,
//maybe imagine a network or use the home network as an example
//phones, lans, a router is ap, but also have a wifi amplifier, does bluetooth affect the wifi here?
//prof said he want the effect of mult nodes on the network metrics of the main node being moderated, does the type of the other networks connected to the ap matter?


//next lets try to pull the results and make graphs, then we could do another network type or idk
//before that check the netanim position of the nodes rq, sta1 should have a perma position kinda


//day3: changed pos sta1 to 15,0 and did some graphs but the graphs look flat might need more interference?
//or maybe more numbers? more crowding and more action in the background?
// am gonna store the results for now, 
//we gonna do a test again tommorow with more complexity for background nodes action and a constant activity for sta1, but its better to have a realistic action
// maybe we could imagine sta1 having a call or idk is this still the goal or too complex for now?





// Default Network Topology
//
//   Wifi 172.11.3.0
//                 AP
//  *    *    *    *
//  |    |    |    | 
// n5   n6   n7   n0 
//

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("WifiMultExperiment");

int
main(int argc, char* argv[])
{
    bool verbose = true;
    uint32_t nWifi = 1;
    bool tracing = true;

    CommandLine cmd(__FILE__);
    
    cmd.AddValue("nWifi", "Number of wifi STA devices", nWifi);
    cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);
    cmd.AddValue("tracing", "Enable pcap tracing", tracing);
    cmd.Parse(argc, argv);

    std::string filePrefix = "hw1-numbers-" + std::to_string(nWifi);

    // The underlying restriction of 18 is due to the grid position. we changed it to 50,
    // allocator's configuration; the grid layout will exceed the
    // bounding box if more than 18 nodes are provided.
    if (nWifi > 50 or nWifi == 0) 
    {
        std::cout << "nWifi should be between 1 and 50; otherwise grid layout exceeds the bounding box"
                  << std::endl;
        return 1;
    }


    if (verbose)
    {
        LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

    
//node initialization -------------------------------------------------
    NodeContainer wifiStaNodes; // stations are like phones and laptops, they connect to the access point, which is like a router
    wifiStaNodes.Create(nWifi);

    NodeContainer wifiApNode;
    wifiApNode.Create(1);// the access point is like a router

// 
    // yans= yet another network simulator
    YansWifiChannelHelper channel = YansWifiChannelHelper::Default(); // 
    YansWifiPhyHelper phy; 
    phy.SetChannel(channel.Create());
    //the channel is used to connect the stations and the access point
    //the phy layer is used to send and receive packets,
    
    WifiMacHelper mac; // 
    Ssid ssid = Ssid("ns-3-ssid");

    WifiHelper wifi;

    NetDeviceContainer staDevices; //stations
    mac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid), "ActiveProbing", BooleanValue(false));
    staDevices = wifi.Install(phy, mac, wifiStaNodes); // kinda like the address thing the way we set it after altering it
    // this installs the devices on the station, with the correct type, also
    // active probing is set to false, cuz its an ap thing not a station thing

    // the ap does active probing, the station just listens for the ap to say 
    //hey im here, and then it connects to it
    NetDeviceContainer apDevices; //access point devices, there is only one ap device, but there are multiple sta devices
    mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
    apDevices = wifi.Install(phy, mac, wifiApNode);


//mobility and positioning--------------------------------------------------
    MobilityHelper mobility;

    // Position STA1 separately at (15, 0)
    NodeContainer sta1Node;
    sta1Node.Add(wifiStaNodes.Get(0)); 

    Ptr<ListPositionAllocator> sta1Position = CreateObject<ListPositionAllocator>();
    sta1Position->Add(Vector(15.0, 0.0, 0.0));

    mobility.SetPositionAllocator(sta1Position);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(sta1Node);


    // Position the remaining STAs closer to the AP
    NodeContainer otherStaNodes;

    for (uint32_t i = 1; i < nWifi; i++)
    {
        otherStaNodes.Add(wifiStaNodes.Get(i));
    }

    if (nWifi > 1)
    {
        
    mobility.SetPositionAllocator("ns3::GridPositionAllocator",
                                  "MinX", DoubleValue(5.0),
                                  "MinY", DoubleValue(0.0),
                                  "DeltaX", DoubleValue(2.5),
                                  "DeltaY", DoubleValue(5.0),
                                  "GridWidth", UintegerValue(3),
                                  "LayoutType", StringValue("RowFirst"));

    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(otherStaNodes);
    }

// can we make this simpler? does it matter that the other stations are further and futher away?
//sta1 is at 5,0 and sta2 is 10,0 then 3 is 15,0
//ap is 0,0

    NodeContainer apNode;
    apNode.Add(wifiApNode.Get(0));

    Ptr<ListPositionAllocator> apPosition = CreateObject<ListPositionAllocator>();
    apPosition->Add(Vector(0.0, 0.0, 0.0));

    mobility.SetPositionAllocator(apPosition);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(apNode);



//netanim------------------------------------------------------------
    AnimationInterface anim(filePrefix + "-netanim.xml");
    // anim.SetConstantPosition(wifiStaNodes.Get(0), 40.0, 40.0);
    // anim.SetConstantPosition(wifiStaNodes.Get(1), 40.0, 30.0);
    // anim.SetConstantPosition(wifiStaNodes.Get(2), 30.0, 50.0);


    InternetStackHelper stack;

    // Disabling IPv6 because it is not necessary to show what we want to demonstrate here.
    // Note: Normal networks typically have both IPv4 and IPv6 enabled.
    stack.SetIpv6StackInstall(false);

    stack.Install(wifiApNode);
    stack.Install(wifiStaNodes);

    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();



    //-----------------------Addresses--------------------------
    Ipv4AddressHelper address;

    address.SetBase("172.11.3.0", "255.255.255.0");

    Ipv4InterfaceContainer staInterfaces;
    Ipv4InterfaceContainer apInterfaces;

    apInterfaces = address.Assign(apDevices);
    staInterfaces = address.Assign(staDevices);

    Ipv4Address sta1Address = staInterfaces.GetAddress(0);

    //server and client-------------------------------------------

    UdpEchoServerHelper echoServer(3456);

    ApplicationContainer serverApps = echoServer.Install(wifiApNode.Get(0));
    serverApps.Start(Seconds(1));
    serverApps.Stop(Seconds(10));

    UdpEchoClientHelper echoClient(apInterfaces.GetAddress(0), 3456);
    echoClient.SetAttribute("MaxPackets", UintegerValue(1000)); //1k is just a limit, the actual number of packets sent will depend on the interval and the simulation time
    echoClient.SetAttribute("Interval", TimeValue(MilliSeconds(100)));
    echoClient.SetAttribute("PacketSize", UintegerValue(2048));


    //currently each sta is a client (including sta1) and sends to server in a loop starting from sta1 to the last sta.
    // however this is not a realistic scenario we need more complex traffic.
    ApplicationContainer clientApps;
    for (uint32_t i = 0; i < nWifi; i++)
    {
        clientApps.Add(echoClient.Install(wifiStaNodes.Get(i)));
    }
   
    clientApps.Start(Seconds(2));
    clientApps.Stop(Seconds(9));



        //dont need it rn
    // Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    
    AsciiTraceHelper ascii;
    phy.EnableAsciiAll(ascii.CreateFileStream(filePrefix + ".tr"));


    Simulator::Stop(Seconds(10));

    if (tracing)
    {
        phy.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);
        //btw we use the helpers to enable pcap and tracing
        phy.EnablePcap(filePrefix + "-ap", apDevices.Get(0)); 
        phy.EnablePcap(filePrefix + "-sta1", staDevices.Get(0));
    }




    Simulator::Run();


// start of the cmd stats here
//its a loop for every flow id, plus the total at the end
    uint32_t SentPackets = 0;
    uint32_t ReceivedPackets = 0;

    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();
    int j = 0;
    float AvgThroughput = 0;
    Time Delay;

    NS_LOG_UNCOND("\n----------Results output ID wise----------");

    for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator
        iter = stats.begin();
        iter != stats.end();
        ++iter)
    {
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(iter->first);
        //skips every flow that isnt sta1, delete the if statement if u want every flow id.
        if (t.sourceAddress != sta1Address &&
            t.destinationAddress != sta1Address)
        {
            continue;
        }

        NS_LOG_UNCOND("\n----------Flow ID: " << iter->first);
        NS_LOG_UNCOND("Src Addr " << t.sourceAddress << " Dst Addr " << t.destinationAddress);
        NS_LOG_UNCOND("Sent Packets = "<< iter->second.txPackets);
        NS_LOG_UNCOND("Received Packets = "<< iter->second.rxPackets);
        NS_LOG_UNCOND("Throughput = " << iter->second.rxBytes * 8.0 / (iter->second.timeLastRxPacket.GetSeconds()-iter->second.timeFirstTxPacket.GetSeconds()) / 1024 << " Kbps");
        NS_LOG_UNCOND("Delay = "<< iter->second.delaySum);


        SentPackets = SentPackets + (iter->second.txPackets);
        ReceivedPackets = ReceivedPackets + (iter->second.rxPackets);
        AvgThroughput = AvgThroughput + (iter->second.rxBytes * 8.0 / (iter->second.timeLastRxPacket.GetSeconds()-iter->second.timeFirstTxPacket.GetSeconds()) / 1024);
        Delay = Delay + (iter->second.delaySum);

        j = j + 1; //flow id increment
    }
    AvgThroughput = AvgThroughput/j;
    NS_LOG_UNCOND("\n----------Total Results of the simulation----------");

    NS_LOG_UNCOND("Total Sent Packets = " << SentPackets);
    NS_LOG_UNCOND("Total Received Packets = " << ReceivedPackets);
    
    NS_LOG_UNCOND("Average Throughput = " << AvgThroughput);
    NS_LOG_UNCOND("Delay = " << Delay);

    NS_LOG_UNCOND("Total Flow Id = " << j);
//end of the cmd stats here

    monitor->SerializeToXmlFile(filePrefix + "-flowmon.xml", true, true);

    Simulator::Destroy();
    return 0;
}
