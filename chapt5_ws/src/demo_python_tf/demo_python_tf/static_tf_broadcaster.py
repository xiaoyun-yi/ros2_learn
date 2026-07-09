import math
import rclpy
from rclpy.node import Node
from tf2_ros import StaticTransformBroadcaster
from geometry_msgs.msg import TransformStamped
from tf_transformations import quaternion_from_euler


class StaticTFBroadcaster(Node):
    def __init__(self):
        super().__init__('static_tf_broadcaster')
        self.static_broadcaster_ = StaticTransformBroadcaster(self)
        self.publish_static_tf()

    def publish_static_tf(self):
        transform = TransformStamped()
        transform.header.stamp = self.get_clock().now().to_msg()
        transform.header.frame_id = 'base_link'
        transform.child_frame_id = 'camera_link'
        transform.transform.translation.x = 1.0
        transform.transform.translation.y = 2.0
        transform.transform.translation.z = 0.0
        #欧拉角转四元数
        rotation_quai = quaternion_from_euler(math.radians(180),0,0)
        transform.transform.rotation.x = rotation_quai[0]
        transform.transform.rotation.y = rotation_quai[1]
        transform.transform.rotation.z = rotation_quai[2]
        transform.transform.rotation.w = rotation_quai[3]
        #发布静态坐标变换
        self.static_broadcaster_.sendTransform(transform)
        self.get_logger().info(f'发布TF: base_link -> camera_link')


def main(args=None):
    rclpy.init(args=args)
    node = StaticTFBroadcaster()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()