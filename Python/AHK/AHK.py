#---IMPORTS-----------------------------------------------#
import pyautogui as pag
import pydirectinput as pdi
import time

#---BODY--------------------------------------------------#
def script1():
    pass
def script2():
    pass
def script3():
    pass
def script4():
    pass
def script5():
    pass
def script6():
    pass

def restart():
    #pdi.click(1400, 14) #Monitor - 1920 x 1080
    #pdi.click(2200, 20) #Monitor - 2560 x 1440
    return 


pdi.PAUSE = 0.05
pdi.FAILSAFE = True
scripts_list = [ #False - script isn't active, True - script is active
    ("Script 1", "Action 1", script1, True),
    ("Script 2", "Action 2", script2, False),
    ("Script 3", "Action 3", script3, True),
    ("Script 4", "Action 4", script4, True),
    ("Script 5", "Action 5", script5, True),
    ("Script 6", "Action 6", script6, True),
]

def ahk():
    active = [(name, desc, func) for name, desc, func, active in scripts_list if active]
    while True:
        print("\n+---Davby's AHK scripts---")
        for i, (name, desc, _) in enumerate(active, 1):
            print(f"| {i}. {name} - {desc}")
        print(f"| {len(active) + 1}. Выключить программу")
        print(f"| {len(active) + 2}. Перезапустить программу\n+", "-" * 25, sep="")

        try:
            choice = int(input("Введите номер пункта: "))
        except ValueError:
            print("\n+---Davby's AHK scripts---")
            print(f"| Введённые данные не являются цифрой!\n+", "-" * 25, sep="")
            continue

        if 1 <= choice <= len(active):
            name, desc, func = active[choice - 1]
            print("\n+---Davby's AHK scripts---")
            print(f"| Выполнение {name} ({desc})...\n+", "-" * 25, sep="")
            try:
                func()
            except Exception as e:
                print("\n+---Davby's AHK scripts---")
                print(f"| Выполнение скрипта остановлено из-за ошибки: {e}\n+", "-" * 25, sep="")
        elif choice == len(active) + 1:
            print("\n+---Davby's AHK scripts---")
            print("| Завершение работы программы...\n+", "-" * 25, sep="")
            break
        elif choice == len(active) + 2:
            print("\n+---Davby's AHK scripts---")
            print(f"| Перезапуск программы...\n+", "-" * 25, sep="")
            time.sleep(1)
            restart()
        else:
            print("\n+---Davby's AHK scripts---")
            print(f"| Пункт ({choice}) не существует.\n+", "-" * 25, sep="")
            continue

#---ACTIONS----------------------------------------------#
if __name__ == '__main__':
    ahk()
