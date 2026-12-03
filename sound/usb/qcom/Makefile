snd-usb-audio-qmi-y := usb_audio_qmi_v01.o qc_audio_offload.o
snd-usb-audio-qmi-y += mixer_usb_offload.o
obj-$(CONFIG_SND_USB_AUDIO_QMI) += snd-usb-audio-qmi.o

# downstream ADSP audio stack (built in only)
obj-$(CONFIG_SND_USB_AUDIO_QMI_LEGACY) += usb_audio_qmi_v01.o usb_audio_qmi_svc.o
