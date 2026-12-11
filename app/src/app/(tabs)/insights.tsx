import { styled } from "nativewind";
import { SafeAreaView as RNSafeAreaView } from "react-native-safe-area-context";
const SafeAreaView = styled(RNSafeAreaView);

import React, { useState, useEffect, useCallback } from "react";
import {
  View,
  Text,
  FlatList,
  TouchableOpacity,
  TextInput,
  Modal,
  BackHandler,
  Image
} from "react-native";

import { MaterialIcons, AntDesign, Foundation } from '@expo/vector-icons';
import { Link, router, Redirect, useFocusEffect } from "expo-router";
import loadingOverlay from "../components/LoadingOverlay";
import axiosInstance from "@/axiosConfig";
import Toast from "react-native-toast-message";
import DeviceCard from "../components/DeviceCard";
import HeaderComponent from "../components/Header";

const UsageCard = ({ item }) => {
  const formattedDate = item?.eventDate
    ? new Date(item.eventDate).toLocaleString()
    : "";
    console.log(JSON.stringify(item));
  return (
    <View className="bg-white mx-4 my-2 p-4 rounded-xl border border-gray-200 shadow-sm">
      <Text className="text-base font-bold text-gray-900">
        {item?.garbageType}
      </Text>
      <Text className="text-sm text-gray-600 mt-1">
        Device ID: {item?.device?.deviceID}
      </Text>
      <Text className="text-xs text-gray-500 mt-1">
        Date: {formattedDate}
      </Text>
      <Text className="text-xs text-gray-400 mt-1">
        ID: {item?._id}
      </Text>
    </View>
  );
};

const insights = () => {
  const [isLoading, setIsLoading] = useState(false);
  const [devices, setDevices] = useState([]);

  const reloadData = async()=>{
        try{
            const response = await axiosInstance.get("/usages/all-usage", {withCredentials: true});
            if(!response.data.success){
                Toast.show({
                    type: 'error',
                    text1: '❌ Error while retrieving your Bin Devices!',
                    text2: response.data.message
                });
                setDevices([]);
            }else{
                //console.log(JSON.stringify(response.data.data));
                setDevices(response.data.data);
            }
        }catch(error){
            console.log("Error while retrieving your Devices! - "+error.message);
            console.log(JSON.stringify(error));
            Toast.show({
                type: 'error',
                text1: '❌ Error while retrieving your Bin Devices!',
                text2: error.response?.data?.message || error.message
            });
            setDevices([]);
        }
  };

  useEffect(() => {
    const runReload = async () => {
      setIsLoading(true);
      await reloadData();
      setIsLoading(false);
    };

    runReload();

    const interval = setInterval(() => {
      runReload();
    }, 30000); // 1 minute (60,000 ms)

    return () => clearInterval(interval);
  }, []);

  return (
    <SafeAreaView className="flex-1 bg-gray-100">
    {isLoading && loadingOverlay()}
    <HeaderComponent subTitle={'Bin Activity History'} />
            

            
            
            {devices.length>0 && <FlatList className="mt-20 mb-20"
                    data={devices}
                    keyExtractor={(item) => item._id}
                    renderItem={({ item }) => <UsageCard item={item} />}
                    contentContainerStyle={{ paddingBottom: 16 }}
                >
                    
                </FlatList>} 
            
            

        </SafeAreaView>
  );
};

export default insights;