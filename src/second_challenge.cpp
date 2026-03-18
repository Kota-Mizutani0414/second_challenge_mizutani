#include "second_challenge/second_challenge.hpp"

SecondChallenge::SecondChallenge()
: Node("second_challenge")
{
    // パブリッシャーの作成 (トピック名: /cmd_vel)
    cmd_vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

    // サブスクライバーの作成 (トピック名: /scan)
    scan_sub_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
        "/scan", 10,
        std::bind(&SecondChallenge::scan_callback, this, std::placeholders::_1));

    // タイマーの作成 (10Hz = 100ms周期で timer_callback を実行)
    auto period = std::chrono::milliseconds(1000 / hz_);
    timer_ = this->create_wall_timer(
        period, std::bind(&SecondChallenge::timer_callback, this));
}

void SecondChallenge::timer_callback()
{
    // 一定周期で制御ループを回す
    set_cmd_vel();
}

void SecondChallenge::scan_callback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
{
    // 取得したLiDARデータをメンバ変数に保存
    scan_data_ = msg;
}

bool SecondChallenge::can_move()
{
    // LiDARのデータが1度でも届いていれば true
    return scan_data_ != nullptr;
}

bool SecondChallenge::is_goal()
{
    // 壁までの距離が 1.0m 以下になったらゴール判定 (true)
    if (calc_distance() <= goal_dist_) {
        return true;
    }
    return false;
}

double SecondChallenge::calc_distance()
{
    // データがない場合は安全のため、十分遠い距離(999.0m)を返す
    if (!can_move()) {
        return 999.0;
    }

    // LiDARの配列の「中央」のデータを取得する
    // ※実機で正面のインデックスが0番目の場合は scan_data_->ranges[0] に変更してください
    int center_index = scan_data_->ranges.size() / 2;
    double front_distance = scan_data_->ranges[center_index];

    return front_distance;
}

void SecondChallenge::run(float velocity, float omega)
{
    geometry_msgs::msg::Twist cmd;
    cmd.linear.x = velocity;   // 前後方向の速度 [m/s]
    cmd.angular.z = omega;     // 回転方向の速度 [rad/s]

    cmd_vel_pub_->publish(cmd);
}

void SecondChallenge::set_cmd_vel()
{
    // 1. データが来ていなければ何もしない
    if (!can_move()) {
        RCLCPP_INFO(this->get_logger(), "状態: /scan データを待機中...");
        return;
    }

    double current_dist = calc_distance();

    // 2. ゴール判定
    if (is_goal()) {
        // 壁から1.0m以下 -> 停止 (速度 0.0)
        RCLCPP_INFO(this->get_logger(), "状態: [停止] 壁まで %.2f m. ゴール到達！", current_dist);
        run(0.0f, 0.0f);
    } else {
        // まだゴールしていない -> 前進 (速度 0.1 m/s)
        RCLCPP_INFO(this->get_logger(), "状態: [前進] 壁まで %.2f m.", current_dist);
        run(velocity, 0.0f);
    }
}