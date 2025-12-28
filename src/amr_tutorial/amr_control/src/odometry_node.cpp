/**
 * @file odometry_node.cpp
 * @brief Diferansiyel sürüş için odometri hesaplama düğümü
 * 
 * Bu düğüm, sol ve sağ tekerlek hareketlerinden robotun odometrisini hesaplar.
 * Gerçek bir robotda kullanılmak üzere tasarlanmıştır.
 * 
 * Abone olduğu topic:
 *   - /wheel_distances (geometry_msgs/Vector3): x=sol_mesafe, y=sağ_mesafe (metre)
 * 
 * Yayınladığı topic:
 *   - /odom (nav_msgs/Odometry): Hesaplanan odometri
 * 
 * Yayınladığı TF:
 *   - odom -> base_footprint
 */

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/vector3.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_ros/transform_broadcaster.h>
#include <cmath>

class OdometryNode : public rclcpp::Node
{
public:
    OdometryNode() : Node("odometry_node")
    {
        // Parametreler
        this->declare_parameter("wheel_separation", 0.26);  // Tekerlek aralığı (metre)
        this->declare_parameter("odom_frame", "odom");
        this->declare_parameter("base_frame", "base_footprint");
        this->declare_parameter("publish_tf", true);
        
        wheel_separation_ = this->get_parameter("wheel_separation").as_double();
        odom_frame_ = this->get_parameter("odom_frame").as_string();
        base_frame_ = this->get_parameter("base_frame").as_string();
        publish_tf_ = this->get_parameter("publish_tf").as_bool();
        
        // Başlangıç konumu
        x_ = 0.0;
        y_ = 0.0;
        theta_ = 0.0;
        
        prev_left_distance_ = 0.0;
        prev_right_distance_ = 0.0;
        first_reading_ = true;
        
        // TF broadcaster
        tf_broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);
        
        // Publisher
        odom_pub_ = this->create_publisher<nav_msgs::msg::Odometry>("odom", 10);
        
        // Subscriber
        wheel_sub_ = this->create_subscription<geometry_msgs::msg::Vector3>(
            "wheel_distances", 10,
            std::bind(&OdometryNode::wheelCallback, this, std::placeholders::_1));
        
        RCLCPP_INFO(this->get_logger(), "Odometry node başlatıldı.");
        RCLCPP_INFO(this->get_logger(), "Tekerlek aralığı: %.3f m", wheel_separation_);
    }

private:
    void wheelCallback(const geometry_msgs::msg::Vector3::SharedPtr msg)
    {
        double left_distance = msg->x;   // Sol teker katedilen mesafe
        double right_distance = msg->y;  // Sağ teker katedilen mesafe
        
        // İlk okuma için referans ayarla
        if (first_reading_) {
            prev_left_distance_ = left_distance;
            prev_right_distance_ = right_distance;
            first_reading_ = false;
            last_time_ = this->now();
            return;
        }
        
        // Delta mesafeler
        double d_l = left_distance - prev_left_distance_;
        double d_r = right_distance - prev_right_distance_;
        
        prev_left_distance_ = left_distance;
        prev_right_distance_ = right_distance;
        
        // Zaman farkı
        rclcpp::Time current_time = this->now();
        double dt = (current_time - last_time_).seconds();
        last_time_ = current_time;
        
        if (dt <= 0.0) {
            return;
        }
        
        // ==================== ODOMETRİ HESAPLAMASI ====================
        // El kitabındaki formüllere göre:
        
        double delta_x, delta_y, delta_theta;
        
        // Düz hareket kontrolü (d_l ≈ d_r)
        const double STRAIGHT_THRESHOLD = 1e-6;
        
        if (std::abs(d_r - d_l) < STRAIGHT_THRESHOLD) {
            // Düz hareket
            double d_center = (d_l + d_r) / 2.0;
            delta_x = d_center * std::cos(theta_);
            delta_y = d_center * std::sin(theta_);
            delta_theta = 0.0;
        } else {
            // Eğik (çembersel) hareket
            // α = (d_r - d_l) / L
            double alpha = (d_r - d_l) / wheel_separation_;
            
            // r = (L/2) * (d_l + d_r) / (d_r - d_l)
            double r = (wheel_separation_ / 2.0) * (d_l + d_r) / (d_r - d_l);
            
            // Δx = r * [cos(θ + α) - cos(θ)]
            // Δy = r * [sin(θ + α) - sin(θ)]
            delta_x = r * (std::cos(theta_ + alpha) - std::cos(theta_));
            delta_y = r * (std::sin(theta_ + alpha) - std::sin(theta_));
            delta_theta = alpha;
        }
        
        // Konumu güncelle
        x_ += delta_x;
        y_ += delta_y;
        theta_ += delta_theta;
        
        // Açıyı [-π, π] aralığında tut
        while (theta_ > M_PI) theta_ -= 2.0 * M_PI;
        while (theta_ < -M_PI) theta_ += 2.0 * M_PI;
        
        // Hız hesaplama
        double v_x = delta_x / dt;
        double v_y = delta_y / dt;
        double omega = delta_theta / dt;
        
        // ==================== ODOMETRİ MESAJI YAYINLA ====================
        auto odom_msg = nav_msgs::msg::Odometry();
        odom_msg.header.stamp = current_time;
        odom_msg.header.frame_id = odom_frame_;
        odom_msg.child_frame_id = base_frame_;
        
        // Pozisyon
        odom_msg.pose.pose.position.x = x_;
        odom_msg.pose.pose.position.y = y_;
        odom_msg.pose.pose.position.z = 0.0;
        
        // Oryantasyon (quaternion)
        tf2::Quaternion q;
        q.setRPY(0.0, 0.0, theta_);
        odom_msg.pose.pose.orientation.x = q.x();
        odom_msg.pose.pose.orientation.y = q.y();
        odom_msg.pose.pose.orientation.z = q.z();
        odom_msg.pose.pose.orientation.w = q.w();
        
        // Hız (robot frame'inde)
        double linear_vel = std::sqrt(v_x * v_x + v_y * v_y);
        odom_msg.twist.twist.linear.x = linear_vel;
        odom_msg.twist.twist.linear.y = 0.0;
        odom_msg.twist.twist.angular.z = omega;
        
        // Kovaryans (basit sabit değerler)
        odom_msg.pose.covariance[0] = 0.01;   // x
        odom_msg.pose.covariance[7] = 0.01;   // y
        odom_msg.pose.covariance[35] = 0.01;  // yaw
        odom_msg.twist.covariance[0] = 0.01;  // vx
        odom_msg.twist.covariance[35] = 0.01; // vyaw
        
        odom_pub_->publish(odom_msg);
        
        // ==================== TF YAYINLA ====================
        if (publish_tf_) {
            geometry_msgs::msg::TransformStamped tf_msg;
            tf_msg.header.stamp = current_time;
            tf_msg.header.frame_id = odom_frame_;
            tf_msg.child_frame_id = base_frame_;
            
            tf_msg.transform.translation.x = x_;
            tf_msg.transform.translation.y = y_;
            tf_msg.transform.translation.z = 0.0;
            
            tf_msg.transform.rotation.x = q.x();
            tf_msg.transform.rotation.y = q.y();
            tf_msg.transform.rotation.z = q.z();
            tf_msg.transform.rotation.w = q.w();
            
            tf_broadcaster_->sendTransform(tf_msg);
        }
    }
    
    // Parametreler
    double wheel_separation_;
    std::string odom_frame_;
    std::string base_frame_;
    bool publish_tf_;
    
    // Durum değişkenleri
    double x_, y_, theta_;
    double prev_left_distance_, prev_right_distance_;
    bool first_reading_;
    rclcpp::Time last_time_;
    
    // ROS2 bileşenleri
    std::unique_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
    rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odom_pub_;
    rclcpp::Subscription<geometry_msgs::msg::Vector3>::SharedPtr wheel_sub_;
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<OdometryNode>());
    rclcpp::shutdown();
    return 0;
}
