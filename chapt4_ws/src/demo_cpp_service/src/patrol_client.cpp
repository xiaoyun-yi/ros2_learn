#include <cstdlib>
#include <ctime>
#include <rclcpp/rclcpp.hpp>
#include "chapt4_interfaces/srv/patrol.hpp"
#include <chrono>
using namespace std::chrono_literals;//可以使用10  100ms  1s  1min  1h等时间单位
using Patrol = chapt4_interfaces::srv::Patrol;
#include "rcl_interfaces/msg/parameter.hpp"
#include "rcl_interfaces/msg/parameter_value.hpp"
#include "rcl_interfaces/msg/parameter_type.hpp"
#include "rcl_interfaces/srv/set_parameters.hpp"
using SetP = rcl_interfaces::srv::SetParameters;

class PatrolClient:public rclcpp::Node{
    public:
    PatrolClient() :Node("patrol_client"){
        patrol_client_=this->create_client<Patrol>("patrol");//客户端
        timer_=this->create_wall_timer(10s,std::bind(&PatrolClient::timer_callback,this)); //定时器
        srand(time(NULL));      
    }

    
    void timer_callback(){
        //检测服务端是否启动
        while(!patrol_client_->wait_for_service(std::chrono::seconds(1))){
            if(!rclcpp::ok()){
                RCLCPP_ERROR(this->get_logger(),"客户端被中断");
                return;
            }
            RCLCPP_INFO(this->get_logger(),"等待服务端启动");
        }
        //构造请求对象
        auto request=std::make_shared<Patrol::Request>();
        request->target_x=rand()%11+1;
        request->target_y=rand()%11+1;
        RCLCPP_INFO(this->get_logger(),"请求巡逻点为：x=%.2f, y=%.2f",request->target_x,request->target_y);
        //发动请求 这边是异步请求
        patrol_client_->async_send_request(request,[&](rclcpp::Client<Patrol>::SharedFuture future) ->void{
            auto response = future.get();  //SharedFuture是一个智能指针，里面存放着服务端返回的结果
            if(response->result==Patrol::Response::SUCCESS){
                RCLCPP_INFO(this->get_logger(),"服务端设置巡逻点成功");
            }else{
                RCLCPP_WARN(this->get_logger(),"服务端设置巡逻点失败");
            }
        }); 
    }
    
    
    //创建客户端，返回请求
    std::shared_ptr<SetP::Response> call_set_parameters(
        rcl_interfaces::msg::Parameter &param)
    {
        // 创建客户端
        auto param_client = this-> create_client<SetP>("/turtle_control_node/set_parameters");
        while (!param_client->wait_for_service(std::chrono::seconds(1))) {
            if (!rclcpp::ok()) {
                RCLCPP_ERROR(this->get_logger(), "客户端被中断");
                return nullptr;
            }
            RCLCPP_INFO(this->get_logger(), "等待参数服务端启动");
        }
        //创建请求对象
        auto request = std::make_shared<SetP::Request>();
        request->parameters.push_back(param);
        //异步发送请求并等待响应
        auto future = param_client->async_send_request(request);
        rclcpp::spin_until_future_complete(this->get_node_base_interface(), future);
        auto response = future.get();
        return response;        

    }

    //更新参数
    void update_server_param_k(double k){
        //创建参数对象
        auto param = rcl_interfaces::msg::Parameter();
        param.name = "k";
        //创建参数值对象
        auto param_value = rcl_interfaces::msg::ParameterValue();
        param_value.type = rcl_interfaces::msg::ParameterType::PARAMETER_DOUBLE;
        param_value.double_value = k;
        param.value = param_value;
        //更新参数
        auto response = call_set_parameters(param);
        if (response==nullptr) {
            RCLCPP_ERROR(this->get_logger(), "更新参数失败");
        } else {
            for (auto result : response->results) {
                if (result.successful) {
                    RCLCPP_INFO(this->get_logger(), "参数更新成功,修改为: k=%.2f", k);
                } else {
                    RCLCPP_ERROR(this->get_logger(), "参数更新失败: %s", result.reason.c_str());
                }
            }
        }

    }

    private:
    rclcpp::Client<Patrol>::SharedPtr patrol_client_;  //客户端
    rclcpp::TimerBase::SharedPtr timer_;  //定时器

};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<PatrolClient>();
    node->update_server_param_k(2.0);  // 更新参数 k 的值为 2.0
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}