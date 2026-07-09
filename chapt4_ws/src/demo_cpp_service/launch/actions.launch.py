import launch
import launch_ros
from ament_index_python.packages import get_package_share_directory

def generate_launch_description():#函数作用 产生launch描述
  #动作1启动其他launch
    action_include_launch = launch.actions.IncludeLaunchDescription(
    launch.launch_description_sources.PythonLaunchDescriptionSource(
      [get_package_share_directory('turtlesim'), '/launch''/multisim.launch.py']))
    #动作2执行ros2 service call命令
    action_executeprocess = launch.actions.ExecuteProcess(
      cmd=['ros2', 'service', 'call', '/turtlesim1/spawn', 'turtlesim/srv/Spawn', '{x: 2.0, y: 2.0, }'])
    #动作3打印日志
    action_log_info = launch.actions .LogInfo(msg='t使用launch 服务来生成海龟')
    #动作4创建一个组动作执行进程                    #定时器
    action_group = launch.actions.GroupAction([launch.action.TimerAction(period=2.0, actions=[action_log_info]),
                                               #
                                               launch.action.TimerAction(period=5.0, actions=[action_executeprocess]),])
    launch_description = launch.LaunchDescription([action_include_launch,action_group])
    
    #合成启动描述并返回
    return launch_description
    


