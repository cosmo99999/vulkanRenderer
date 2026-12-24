cd shaders
for file in *.slang; do
  fileName="${file%.*}"
  /home/roryc/vulkansdk/1.4.357.1/x86_64/bin/slangc "$file" -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name -entry vertMain -entry fragMain -o "$fileName".spv
  echo "Compiled $fileName.spv"
done
cd ..
