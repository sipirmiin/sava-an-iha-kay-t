#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

// Gerekli olacaksa GStreamer backend'ini kullanmak için bu eklendi
#ifndef CV_CAP_GSTREAMER
    #define CV_CAP_GSTREAMER 1
#endif

class VideoWriterNode : public rclcpp::Node
{
public:
    VideoWriterNode() : Node("video_writer")
    {
        is_recording_ = false;

        control_sub_ = this->create_subscription<std_msgs::msg::String>(
            "/kayit/kontrol",
            10,
            std::bind(&VideoWriterNode::controlCallback, this, std::placeholders::_1)
        );

        image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
            "/camera/image_raw",
            10,
            std::bind(&VideoWriterNode::imageCallback, this, std::placeholders::_1)
        );

        RCLCPP_INFO(this->get_logger(), "Video Writer C++ Node is ready.");
    }

private:
    bool is_recording_;
    cv::VideoWriter writer_;
    std::string output_file_;

    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr control_sub_;
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;

    void startRecording()
    {
        if (is_recording_)
        {
            RCLCPP_WARN(this->get_logger(), "Recording already active!");
            return;
        }

        // 🎥 Kayıt dosya adı
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);

        char buffer[100];
        std::strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", std::localtime(&t));

        // .avi formatını bırakalım
        output_file_ = "/home/sipirmin/ros2_ws/video_output/video_" + std::string(buffer) + ".avi";

        int width  = 640;
        int height = 480;
        int fps    = 30;

        // --- GStreamer ile Deneme ---
        // GStreamer için pipeline: BGR kareleri al, x264 ile sıkıştır, avi kapsayıcısına yaz, dosyaya kaydet
        // Bu, eksik FFmpeg desteğini atlatmak için güçlü bir yoldur.
        std::string pipeline = (
            "appsrc ! videoconvert ! x264enc tune=zerolatency ! "
            "queue ! avimux ! filesink location=" + output_file_
        );

        writer_.open(
            pipeline,
            cv::CAP_GSTREAMER, // GStreamer backend'ini kullan
            fps,
            cv::Size(width, height),
            true // isColor: Renkli görüntü
        );

        if (!writer_.isOpened())
        {
            RCLCPP_WARN(this->get_logger(), "GStreamer açılamadı, eski FFmpeg/XVID yöntemine dönülüyor...");
            
            // --- Yedekleme: FFmpeg/XVID Yöntemi ---
            writer_.open(
                output_file_,
                cv::VideoWriter::fourcc('X','V','I','D'), 
                fps,
                cv::Size(width, height)
            );
            
            if (!writer_.isOpened())
            {
                 RCLCPP_ERROR(this->get_logger(), "Hem GStreamer hem de FFmpeg/XVID açılamadı. Video yazma bağımlılığı eksik!");
                 return;
            }
        }

        is_recording_ = true;
        RCLCPP_INFO(this->get_logger(), "Recording STARTED → %s", output_file_.c_str());
    }

    void stopRecording()
    {
        if (!is_recording_)
        {
            RCLCPP_WARN(this->get_logger(), "Recording already stopped!");
            return;
        }

        writer_.release();
        is_recording_ = false;

        RCLCPP_INFO(this->get_logger(), "Recording STOPPED. Saved: %s", output_file_.c_str());
    }

    void controlCallback(const std_msgs::msg::String::SharedPtr msg)
    {
        std::string cmd = msg->data;

        if (cmd == "start")
            startRecording();
        else if (cmd == "stop")
            stopRecording();
        else
            RCLCPP_WARN(this->get_logger(), "Unknown command: %s", cmd.c_str());
    }

    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        if (!is_recording_)
            return;
        
        if (!writer_.isOpened())
        {
            RCLCPP_ERROR(this->get_logger(), "Writer closed unexpectedly!");
            is_recording_ = false;
            return;
        }

        try
        {
            // YUV'den daha kararlı olan BGR8 formatını kullanmaya devam ediyoruz
            cv::Mat frame = cv_bridge::toCvCopy(msg, "bgr8")->image;

            // Çözünürlük kontrolü yoruma alındığı için burada sorun yok.

            writer_.write(frame);
        }
        catch (std::exception &e)
        {
            RCLCPP_ERROR(this->get_logger(), "cv_bridge exception: %s", e.what());
            stopRecording();
        }
    }
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VideoWriterNode>());
    rclcpp::shutdown();
    return 0;
}