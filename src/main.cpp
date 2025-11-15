#include <stdio.h>
#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <atomic>
#include <signal.h>
#include <algorithm>

#define KEY_LEFT_ARROW  2424832
#define KEY_RIGHT_ARROW 2555904
#define KEY_UP_ARROW    2490368
#define KEY_DOWN_ARROW  2621440
#define KEY_A           97
#define KEY_Z           122
#define KEY_E           101
#define KEY_R           114

std::vector<std::string> listDevices() {
    std::vector<std::string> devices;
    for (int i = 0; i < 128; i++) {
        // Try to open the camera of index i
        cv::VideoCapture cap(cv::CAP_DSHOW + i);
        if (!cap.isOpened()) { break; }

        // Get the camera name
        devices.push_back(cap.getBackendName());
    }

    // Return the device list
    return devices;
}

std::atomic_bool run = true;
void sigintHandler(int sig) {
    run = false;
}

int main() {
    // Disable useless logging
    cv::utils::logging::setLogLevel(cv::utils::logging::LogLevel::LOG_LEVEL_WARNING);

    // // List available cameras
    // auto devs = listDevices();
    // for (const auto& d : devs) {
    //     printf("%s\n", d.c_str());
    // }

    // Open the device
    cv::VideoCapture cap(cv::CAP_DSHOW);
    int width = cap.get(cv::CAP_PROP_FRAME_WIDTH);
    int height = cap.get(cv::CAP_PROP_FRAME_HEIGHT);

    // Catch SIGINT
    signal(SIGINT, sigintHandler);

    // Capture frames until interrupted
    cv::Mat target;
    cv::Mat frame;
    uint64_t frameNum = 0;
    int targetX = width/2;
    int targetY = height/2;
    bool tracking = false;
    while(run) {
        // Grab a frame of video
        cap >> frame;
        if (frame.empty()) { break; }

        // Do tracking
        bool locked = false;
        if (tracking) {
            // Extract the search area
            cv::Mat searchArea;
            frame(cv::Rect(targetX - 64, targetY - 64, 128, 128)).convertTo(searchArea, CV_32FC3);
            searchArea -= cv::mean(searchArea);
            
            // Convolve the images
            cv::Mat convComp;
            cv::filter2D(searchArea, convComp, -1, target);

            // Add up the components (TODO: It's biased!!!!, should be UNWEIGHTED SUM!!!)
            cv::Mat conv; 
            cv::cvtColor(convComp, conv, cv::COLOR_BGR2GRAY);

            // Find the maximum
            double minVal; 
            double maxVal; 
            cv::Point minLoc; 
            cv::Point maxLoc;
            cv::minMaxLoc(conv, &minVal, &maxVal, &minLoc, &maxLoc );

            // Compute the error
            int errX = maxLoc.x - 64;
            int errY = maxLoc.y - 64;
            double test = maxVal / 261120.0;
            printf("Err: %d,%d - Corr: %lf\n", errX, errY, maxVal / 261120.0);

            // Update the position
            targetX = std::clamp<int>(targetX + errX, 65, width - 65);
            targetY = std::clamp<int>(targetY + errY, 65, height - 65);

            // If the error is low enough, update the tracking image
            locked = (abs(errX) < 1 && abs(errY) < 1);
            if (locked) {
                // Extract the new target
                searchArea(cv::Rect(48, 48, 32, 32)).copyTo(target);

                // Normalize the target
                target -= cv::mean(target);
            }
        }

        // Show the image
        cv::Mat dframe;
        frame.copyTo(dframe);
        if (tracking) {
            frame(cv::Rect(targetX - 64, targetY - 64, 128, 128)).copyTo(dframe(cv::Rect(0, 0, 128, 128)));
            cv::putText(dframe, "TRACKING", cv::Point(5, 15), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0, 0, 255, 255), 2);
        }
        cv::rectangle(dframe, cv::Rect(targetX - 16, targetY - 16, 32, 32), tracking ? cv::Scalar(0, 0, 255, 255) : cv::Scalar(0, 255, 0, 255), 2);
        cv::rectangle(dframe, cv::Rect(targetX - 64, targetY - 64, 128, 128), tracking ? cv::Scalar(0, 0, 255, 255) : cv::Scalar(0, 255, 0, 255), 2);
        cv::imshow("Display", dframe);

        // Run event loop and check if it should exit
        int key = cv::pollKey();
        switch (key) {
        case KEY_LEFT_ARROW:
            targetX -= 16;
            break;

        case KEY_RIGHT_ARROW:
            targetX += 16;
            break;

        case KEY_UP_ARROW:
            targetY -= 16;
            break;

        case KEY_DOWN_ARROW:
            targetY += 16;
            break;

        case KEY_A:
            tracking = !tracking;
            
            {
                // Extract the search area
                cv::Mat searchArea;
                frame(cv::Rect(targetX - 64, targetY - 64, 128, 128)).convertTo(searchArea, CV_32FC3);

                // Extract the new target
                searchArea(cv::Rect(48, 48, 32, 32)).copyTo(target);

                // Normalize the target
                target -= cv::mean(target);
            }
            

            break;

        case -1:
            break;

        default:
            printf("KEY: %d\n", key);
            break;
        }

        // Increment the frame counter
        frameNum++;
    }

    printf("All done!\n");
    return 0;
}