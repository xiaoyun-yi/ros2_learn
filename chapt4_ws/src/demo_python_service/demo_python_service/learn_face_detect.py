import face_recognition
import cv2
from ament_index_python.packages import get_package_share_directory
#这边倒入的是一个函数 获取功能包的绝对路径

def main():
    #获取默认图片路径  /home/swf/chapt4/chapt4_ws/src/demo_python_service/resource/default.jpg
    default_image_path = get_package_share_directory('demo_python_service') + '/resource/default.jpg'
    #opencv加载图片
    image = cv2.imread(default_image_path)
    #查找图像中所有人脸的位置  参数包括 图片，number_of_times_to_upsample=1是上采样次数，model='hog'是使用的模型
    face_locations = face_recognition.face_locations(image,number_of_times_to_upsample=1, model='hog')
    #hog模型 检测速度快但是准确率不高  cnn模型 检测速度慢但是准确率高

    for top ,right, bottom, left in face_locations:
        cv2.rectangle(image, (left, top), (right, bottom), (255,0, 0, 0), 4)#绘制一个矩形框 颜色为蓝色 线宽为4
        #里面的参数是图片，左上角坐标和右下角坐标 颜色为蓝色 线宽为4
    cv2.imshow('Face Detection', image)
    cv2.waitKey(0)