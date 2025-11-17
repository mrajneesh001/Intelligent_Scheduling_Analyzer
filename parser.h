#ifndef PARSER_H_INCLUDED
#define PARSER_H_INCLUDED

#include <bits/stdc++.h>

using namespace std;

/** This file handles parsing the data we are going to work with **/
/** It also holds all the global variables we parse into         **/


string operation;
int last_instant, process_count;
vector<pair<char, int>> algorithms;
vector<tuple<string,int,int>> processes;
vector<tuple<string,int,int,vector<pair<int,int>>>> processesWithIO; // name, arrival, service, IO bursts
vector<vector<char>>timeline;
unordered_map<string,int>processToIndex;
unordered_map<string, double> weights;


//Results

vector<int>finishTime;
vector<int>turnAroundTime;
vector<float>normTurn;


void parse_algorithms(string algorithm_chunk)
{
    stringstream stream(algorithm_chunk);
    while (stream.good())
    {
        string temp_str;
        getline(stream, temp_str, ',');
        stringstream ss(temp_str);
        getline(ss, temp_str, '-');
        char algorithm_id = temp_str[0];
        getline(ss, temp_str, '-');

        // Validate the quantum value before calling stoi
        int quantum = -1;
        if (!temp_str.empty() && all_of(temp_str.begin(), temp_str.end(), ::isdigit)) {
            quantum = stoi(temp_str);
        } else if (!temp_str.empty()) {
            cerr << "Warning: Invalid quantum value for algorithm " << algorithm_id << endl;
        }

        algorithms.push_back(make_pair(algorithm_id, quantum));
    }
}

void parse_processes()
{
    string process_chunk, process_name;
    int process_arrival_time, process_service_time;
    for(int i=0; i<process_count; i++)
    {
        cin >> process_chunk;

        stringstream stream(process_chunk);
        string temp_str;
        
        // Parse process name
        getline(stream, temp_str, ',');
        process_name = temp_str;
        
        // Parse arrival time
        getline(stream, temp_str, ',');
        process_arrival_time = stoi(temp_str);
        
        // Parse service time
        getline(stream, temp_str, ',');
        process_service_time = stoi(temp_str);

        // Parse I/O bursts (if any)
        vector<pair<int,int>> ioBursts;
        while (getline(stream, temp_str, ',')) {
            // Parse I/O burst in format "startTime:duration"
            size_t colonPos = temp_str.find(':');
            if (colonPos != string::npos) {
                int ioStart = stoi(temp_str.substr(0, colonPos));
                int ioDuration = stoi(temp_str.substr(colonPos + 1));
                ioBursts.push_back(make_pair(ioStart, ioDuration));
            }
        }

        processes.push_back( make_tuple(process_name, process_arrival_time, process_service_time) );
        processesWithIO.push_back( make_tuple(process_name, process_arrival_time, process_service_time, ioBursts) );
        processToIndex[process_name] = i;
    }
}

void parse()
{
    string algorithm_chunk;
    cin >> operation >> algorithm_chunk >> last_instant >> process_count;

    parse_algorithms(algorithm_chunk);
    parse_processes();

    if (operation == "ANALYSIS") {
        // Parse weights for metrics
        string weight_chunk;
        cin >> weight_chunk;
        stringstream stream(weight_chunk);
        double totalWeight = 0.0;

        while (stream.good()) {
            string temp_str;
            getline(stream, temp_str, ',');
            if (temp_str.empty()) break;
            stringstream ss(temp_str);

            string metric;
            double weight;
            getline(ss, metric, ':');
            ss >> weight;

            // Skip contextSwitches and cpuUtilization
            if (metric == "contextSwitches" || metric == "cpuUtilization") {
                cerr << "Warning: Ignoring weight for " << metric << " as it is not used in scoring.\n";
                continue;
            }

            weights[metric] = weight;
            totalWeight += weight;
        }

        // Validate that the total weight equals 1.0
        if (abs(totalWeight - 1.0) > 1e-4) {
            cerr << "Error: Weights must sum to 1.0.\n";
            exit(1);
        }
    }
    finishTime.resize(process_count);
    turnAroundTime.resize(process_count);
    normTurn.resize(process_count);
    timeline.resize(last_instant);
    for (int i = 0; i < last_instant; i++)
        for (int j = 0; j < process_count; j++)
            timeline[i].push_back(' ');
}


#endif // PARSER_H_INCLUDED
