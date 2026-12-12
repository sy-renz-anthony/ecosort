import {
  View,
  Text,
  TouchableOpacity,
} from "react-native";
import { Ionicons } from "@expo/vector-icons";

const HomeNotificationCard =(notification)=>{
    return(
        <View className="bg-amber-50 border border-amber-200 rounded-2xl p-4 mb-6 shadow-sm">
            <View className="flex-row items-start justify-between">
              <View className="flex-row items-center space-x-3 flex-1">
                <View className="bg-amber-100 p-2 rounded-xl">
                  <Ionicons name="warning-outline" size={22} color="#b45309" />
                </View>
                <View className="flex-1 ml-3">
                  <Text className="text-sm font-bold text-amber-900">
                    {notification.notification.title}
                  </Text>
                  <Text className="text-xs text-amber-700 mt-0.5 leading-relaxed">
                    {notification.notification.message}
                  </Text>
                </View>
              </View>
              <TouchableOpacity 
                onPress={() => {notification.notification.visible=false}}
                className="p-1"
              >
                <Ionicons name="close" size={18} color="#b45309" />
              </TouchableOpacity>
            </View>
        </View>
    );
}

export default HomeNotificationCard;