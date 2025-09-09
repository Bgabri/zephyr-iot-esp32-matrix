set -e
# set -x

app_dir=app

build_args="-b esp32s3_matrix/esp32s3/procpu ${app_dir} -- -DOVERLAY_CONFIG=debug.conf"

if [[ " $@ " =~ " -p " ]]; then
        west build --pristine ${build_args}
else
        west build ${build_args}
fi
echo -e "\033[34m==========================\033[0m"
        echo -e "         Flashing         "
echo -e "\033[34m==========================\033[0m"

sudo west flash
west espressif monitor