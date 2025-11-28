#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <vector>
#include <string>
#include <algorithm> // std::find ve std::transform için
#include <cctype>    // ::tolower ve ::toupper için

// C++'ta sınıf adı genellikle dosya adıyla aynı olur.
class VideoRecorderControlNode : public rclcpp::Node
{
public:
    // Kurucu (Constructor)
    VideoRecorderControlNode()
        : Node("video_recorder_control_node"), 
          is_recording_(false),
          // --- HATA DÜZELTİLDİ: const üyeler Kurucu Başlangıç Listesi'nde değer alıyor ---
          // 1. KAYDI BAŞLATAN DURUMLARIN LİSTESİ
          RECORD_START_STATES_({
              "KAMIKAZE ACTIVE",
              "KITLENME ACTIVE"
          }),
          // 2. KAYDI DURDURAN DURUMLAR
          RECORD_STOP_STATES_({
              "IDLE",
              "LANDED",
              "MISSION_COMPLETE",
              "RETURN_HOME"
          })
          // -------------------------------------------------------------------------------
    {
        
        // PUBLISHER (Yayıncı) oluşturma: Kontrol sinyallerini yayınlar
        control_publisher_ = this->create_publisher<std_msgs::msg::String>(
            "/kayit/kontrol", 10
        );

        // SUBSCRIBER (Abone): Merkezi durum topic'ine abone ol
        state_subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "/state", 10,
            // Geri çağırma fonksiyonunu bağla
            std::bind(&VideoRecorderControlNode::state_callback, this, std::placeholders::_1)
        );

        RCLCPP_INFO(this->get_logger(), "Video Recorder Control Node Ready. Listening to /state topic");
    }

private:
    // Üye Değişkenleri (Member Variables)
    bool is_recording_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr control_publisher_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr state_subscriber_;
    
    // Sabit (const) durum listeleri
    const std::vector<std::string> RECORD_START_STATES_;
    const std::vector<std::string> RECORD_STOP_STATES_;

    // Yöntemler (Methods)

    void publish_control_command(const std::string& command)
    {
        /** Kayıt düğümüne (VideoWriterNode) kontrol sinyali yayınlar. */
        auto msg = std_msgs::msg::String();
        
        // Komutu küçük harfe dönüştür (ROS 2 mesajı için 'start' veya 'stop' komutları)
        std::string lower_command = command;
        std::transform(lower_command.begin(), lower_command.end(), lower_command.begin(), 
                       ::tolower);

        msg.data = lower_command;
        control_publisher_->publish(msg);
        RCLCPP_INFO(this->get_logger(), "COMMAND SENT: Published '%s' to /kayit/kontrol topic.", msg.data.c_str());
    }

    void state_callback(const std_msgs::msg::String::SharedPtr msg)
    {
        /** Merkezi durum topic'inden gelen mesajı işler. */
        
        // Gelen mesaj verisini al ve büyük harfe dönüştürerek listelerle karşılaştırılabilir hale getir.
        std::string current_state = msg->data;
        std::transform(current_state.begin(), current_state.end(), current_state.begin(), 
                       ::toupper); 

        // std::find kullanarak gelen durumun başlatma listesinde olup olmadığını kontrol et.
        auto is_start_state = std::find(RECORD_START_STATES_.begin(), 
                                        RECORD_START_STATES_.end(), 
                                        current_state) != RECORD_START_STATES_.end();

        // std::find kullanarak gelen durumun durdurma listesinde olup olmadığını kontrol et.
        auto is_stop_state = std::find(RECORD_STOP_STATES_.begin(), 
                                       RECORD_STOP_STATES_.end(), 
                                       current_state) != RECORD_STOP_STATES_.end();

        // --- A. BAŞLATMA MANTIĞI ---
        if (is_start_state) {
            if (!is_recording_) {
                RCLCPP_INFO(this->get_logger(), "STATUS CHANGE: '%s' detected. STARTING recording.", current_state.c_str());
                this->publish_control_command("start");
                is_recording_ = true;
            }
        }

        // --- B. DURDURMA MANTIĞI ---
        else if (is_stop_state) {
            if (is_recording_) {
                RCLCPP_INFO(this->get_logger(), "STATUS CHANGE: '%s' detected. STOPPING recording.", current_state.c_str());
                this->publish_control_command("stop");
            }
            // Durum ne olursa olsun, durdurma durumunda is_recording_ false olur.
            is_recording_ = false;
        }
    }
};

// --- main fonksiyonu ---
int main(int argc, char * argv[])
{
    // 1. ROS bağlamını başlat
    rclcpp::init(argc, argv);
    
    // 2. Düğüm örneğini oluştur ve paylaşımlı işaretçi ile yönet
    auto video_recorder_node = std::make_shared<VideoRecorderControlNode>();
    
    // 3. Düğümü döndür (spin) - Geri çağırma fonksiyonlarını dinlemeye başla.
    rclcpp::spin(video_recorder_node);
    
    // 4. ROS'u kapat.
    rclcpp::shutdown();
    return 0;
}