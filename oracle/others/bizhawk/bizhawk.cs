// Plays a movie on BizHawk's NesHawk or QuickNes core, without a window, and
// writes the same as smb_fceux.
//
//   smb_bizhawk ROM MOVIE.inp [quicknes | subneshawk [MOVIE.ram]] > FRAMES
//
// A SubNESHawk movie has an input for each time the pads are taken. It still
// writes a frame per picture.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using BizHawk.Emulation.Common;
using BizHawk.Emulation.Cores.Consoles.Nintendo.QuickNES;
using BizHawk.Emulation.Cores.Nintendo.NES;
using BizHawk.Emulation.Cores.Nintendo.SubNESHawk;

class Files : ICoreFileProvider {
  public string GetRetroSaveRAMDirectory(string path) => ".";
  public string GetRetroSystemPath(string path) => ".";
  public string GetUserPath(string system, bool temp) => ".";
  public byte[] GetFirmware(FirmwareID id, string message = null) => null;
  public byte[] GetFirmwareOrThrow(FirmwareID id, string message = null) => throw new Exception(message);
  public (byte[] FW, GameInfo Game) GetFirmwareWithGameInfoOrThrow(FirmwareID id, string message = null) => throw new Exception(message);
}

class Pads : IController {
  // From the highest bit, as the game stores them.
  static readonly string[] Names = { "A", "B", "Select", "Start", "Up", "Down", "Left", "Right" };
  public byte Command, One, Two;
  public ControllerDefinition Definition { get; set; }
  public IReadOnlyCollection<(string Name, int Strength)> GetHapticsSnapshot() => Array.Empty<(string, int)>();
  public int AxisValue(string name) => 0;
  public void SetHapticChannelStrength(string name, int strength) { }
  public bool IsPressed(string button) {
    if (button == "Reset") return (Command & 1) != 0;
    if (button == "Power") return (Command & 2) != 0;
    if (button.Length < 4 || button[0] != 'P') return false;
    int i = Array.IndexOf(Names, button.Substring(3));
    return i >= 0 && ((button[1] == '1' ? One : Two) >> (7 - i) & 1) != 0;
  }
}

static class Program {
  static int Main(string[] args) {
    if (args.Length < 2) {
      Console.Error.WriteLine("usage: smb_bizhawk ROM MOVIE.inp [quicknes | subneshawk [MOVIE.ram]] > FRAMES");
      return 2;
    }
    Console.SetOut(Console.Error); // the cores have things to say
    byte[] rom = File.ReadAllBytes(args[0]), movie = File.ReadAllBytes(args[1]);
    int count = BitConverter.ToInt32(movie, 4);
    var comm = new CoreComm(Console.Error.WriteLine, (text, _) => Console.Error.WriteLine(text), new Files(), CoreComm.CorePreferencesFlags.None);
    string games = Path.Combine(AppContext.BaseDirectory, "gamedb"); // what NesHawk knows cartridges by
    Database.InitializeDatabase(games, games, true);
    BootGodDb.Initialize(games);
    bool parts = args.Length > 2 && args[2] == "subneshawk";
    IEmulator core;
    if (args.Length > 2 && args[2] == "quicknes") {
      core = new QuickNES(rom, new QuickNES.QuickNESSettings(), new QuickNES.QuickNESSyncSettings());
    } else {
      var sync = new NES.NESSyncSettings();
      if (args.Length > 3) sync.InitialWRamStatePattern = File.ReadAllBytes(args[3]);
      var game = new GameInfo { Name = "smb", System = "NES" };
      core = parts ? new SubNESHawk(comm, game, rom, new NES.NESSettings(), sync) : new NES(comm, game, rom, new NES.NESSettings(), sync);
    }
    var ram = core.ServiceProvider.GetService<IMemoryDomains>()["RAM"];
    var polls = core.ServiceProvider.GetService<IInputPollable>();
    var pads = new Pads { Definition = core.ControllerDefinition };
    using var output = new BufferedStream(Console.OpenStandardOutput(), 1 << 16);
    void Dump() {
      for (int i = 0; i < 0x800; i++) output.WriteByte(ram.PeekByte(i));
    }
    Dump();
    for (int i = 0; i < count + 8; i++) { // a few more, to see a last lag frame through
      bool over = i >= count;
      pads.Command = over ? (byte)0 : movie[8 + i * 3];
      pads.One = over ? (byte)0 : movie[9 + i * 3];
      pads.Two = over ? (byte)0 : movie[10 + i * 3];
      if (!core.FrameAdvance(pads, false, false) && parts) continue;
      output.WriteByte((byte)(polls.IsLagFrame ? 1 : 0));
      Dump();
    }
    return 0;
  }
}
