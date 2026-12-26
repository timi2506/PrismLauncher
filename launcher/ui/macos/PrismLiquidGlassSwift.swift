// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Prism Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

import AppKit
import Combine
import SwiftUI

@objc public enum PrismSwiftGlassKind: Int {
    case circle = 0
    case capsule = 1
    case hexProminent = 2
    case standardButton = 3
    case prominentButton = 4
}

struct RoundedHexagon: InsettableShape {
    var cornerRadius: CGFloat = 11.0
    var insetAmount: CGFloat = 0.0

    nonisolated func inset(by amount: CGFloat) -> some InsettableShape {
        var copy = self
        copy.insetAmount += amount
        return copy
    }

    nonisolated func path(in rect: CGRect) -> Path {
        let rRect = rect.insetBy(dx: insetAmount, dy: insetAmount)
        let cx = rRect.midX
        let cy = rRect.midY
        let rx = max(1.0, rRect.width * 0.5 - 1.0)
        let ry = max(1.0, rRect.height * 0.5 - 1.0)
        let r = min(rx / 0.8660254, ry)

        var pts: [CGPoint] = []
        pts.reserveCapacity(6)
        for i in 0..<6 {
            let angle = (CGFloat.pi / 3.0) * CGFloat(i) - (CGFloat.pi / 2.0)
            pts.append(CGPoint(x: cx + r * cos(angle), y: cy + r * sin(angle)))
        }

        var path = Path()
        let startMid = CGPoint(x: (pts[5].x + pts[0].x) * 0.5, y: (pts[5].y + pts[0].y) * 0.5)
        path.move(to: startMid)
        for i in 0..<6 {
            let curr = pts[i]
            let next = pts[(i + 1) % 6]
            path.addArc(tangent1End: curr, tangent2End: next, radius: cornerRadius)
        }
        path.closeSubpath()
        return path
    }
}

final class PrismSwiftButtonModel: ObservableObject {
    @Published var kind: PrismSwiftGlassKind = .standardButton
    @Published var title: String = ""
    @Published var symbolName: String = ""
    @Published var customImage: NSImage? = nil
    @Published var tintColor: NSColor? = nil
    @Published var glyphColor: NSColor? = nil
    @Published var isEnabled: Bool = true
    var action: (() -> Void)? = nil
}

struct PrismMaterialShapeButtonStyle<S: InsettableShape>: ButtonStyle {
    let shape: S
    let tint: Color?

    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .background {
                if let tint = tint {
                    ZStack {
                        shape.fill(.regularMaterial)
                        shape.fill(tint.opacity(configuration.isPressed ? 0.76 : 0.90))
                        shape.fill(
                            LinearGradient(
                                colors: [Color.white.opacity(0.22), Color.clear],
                                startPoint: .top,
                                endPoint: .bottom
                            )
                        )
                    }
                } else {
                    ZStack {
                        shape.fill(.regularMaterial)
                        shape.fill(Color.white.opacity(configuration.isPressed ? 0.16 : 0.06))
                    }
                }
            }
            .overlay {
                shape.strokeBorder(
                    Color.white.opacity(tint != nil ? 0.26 : 0.20),
                    lineWidth: 0.75
                )
            }
            .scaleEffect(configuration.isPressed ? 0.96 : 1.0)
            .animation(.easeOut(duration: 0.12), value: configuration.isPressed)
    }
}

struct PrismSwiftGlassButtonView: View {
    @ObservedObject var model: PrismSwiftButtonModel

    private static let forceMaterialFallback: Bool = {
        ProcessInfo.processInfo.environment["PRISM_FORCE_MATERIAL_FALLBACK"] == "1"
    }()

    private var resolvedTint: Color {
        if let c = model.tintColor {
            return Color(nsColor: c)
        }
        return Color(red: 0.573, green: 0.890, blue: 0.345)
    }

    private var resolvedGlyphColor: Color {
        if let c = model.glyphColor {
            return Color(nsColor: c)
        }
        return .primary
    }

    @ViewBuilder
    private func buttonContent(horizontalPadding: CGFloat = 10) -> some View {
        switch model.kind {
        case .hexProminent:
            ZStack {
                if !model.symbolName.isEmpty {
                    Image(systemName: model.symbolName)
                        .font(.system(size: 22, weight: .bold))
                        .foregroundStyle(resolvedGlyphColor)
                        .offset(x: model.symbolName == "play.fill" ? 2.0 : 0.0)
                } else if let img = model.customImage {
                    Image(nsImage: img)
                        .resizable()
                        .scaledToFit()
                        .frame(width: 22, height: 22)
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .contentShape(RoundedHexagon(cornerRadius: 11.0))

        case .circle:
            ZStack {
                if let img = model.customImage {
                    Image(nsImage: img)
                        .resizable()
                        .scaledToFit()
                        .frame(width: 15, height: 15)
                        .foregroundStyle(resolvedGlyphColor)
                } else if !model.symbolName.isEmpty {
                    let isChevron = model.symbolName == "chevron.down"
                    Image(systemName: model.symbolName)
                        .font(.system(size: isChevron ? 9.5 : 14.0, weight: isChevron ? .semibold : .medium))
                        .foregroundStyle(resolvedGlyphColor)
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .contentShape(Circle())

        case .capsule:
            HStack(spacing: 4) {
                Text(model.title)
                    .font(.system(size: 12.5, weight: .medium))
                    .foregroundStyle(resolvedGlyphColor)
                    .lineLimit(1)
                if !model.symbolName.isEmpty {
                    Image(systemName: model.symbolName)
                        .font(.system(size: 10, weight: .semibold))
                        .foregroundStyle(resolvedGlyphColor.opacity(0.85))
                }
            }
            .padding(.horizontal, 10)
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .contentShape(Capsule())

        case .standardButton, .prominentButton:
            HStack(spacing: 5) {
                if let img = model.customImage {
                    Image(nsImage: img)
                        .resizable()
                        .scaledToFit()
                        .frame(width: 14, height: 14)
                } else if !model.symbolName.isEmpty {
                    Image(systemName: model.symbolName)
                        .font(.system(size: 12.5, weight: .medium))
                }
                if !model.title.isEmpty {
                    Text(model.title)
                        .font(.system(size: 13, weight: model.kind == .prominentButton ? .semibold : .medium))
                        .lineLimit(1)
                }
            }
            .foregroundStyle(resolvedGlyphColor)
            .padding(.horizontal, horizontalPadding)
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .contentShape(Capsule())
        }
    }

    var body: some View {
        let baseButton = Button(action: {
            if model.isEnabled {
                model.action?()
            }
        }) {
            buttonContent()
        }
        .buttonStyle(.plain)
        .disabled(!model.isEnabled)
        .opacity(model.isEnabled ? 1.0 : 0.45)
        .environment(\.colorScheme, .dark)

        if #available(macOS 26.0, *), !Self.forceMaterialFallback {
            GlassEffectContainer {
                switch model.kind {
                case .hexProminent:
                    baseButton
                        .glassEffect(.regular.tint(resolvedTint).interactive(), in: RoundedHexagon(cornerRadius: 11.0))
                case .circle:
                    baseButton
                        .glassEffect(.regular.interactive(), in: .circle)
                case .capsule, .standardButton:
                    baseButton
                        .glassEffect(.regular.interactive(), in: .capsule)
                case .prominentButton:
                    baseButton
                        .glassEffect(.regular.tint(resolvedTint).interactive(), in: .capsule)
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity)
        } else {
            switch model.kind {
            case .hexProminent:
                Button(action: {
                    if model.isEnabled {
                        model.action?()
                    }
                }) {
                    buttonContent()
                }
                .buttonStyle(PrismMaterialShapeButtonStyle(shape: RoundedHexagon(cornerRadius: 11.0), tint: resolvedTint))
                .disabled(!model.isEnabled)
                .opacity(model.isEnabled ? 1.0 : 0.45)
                .environment(\.colorScheme, .dark)
            case .circle:
                Button(action: {
                    if model.isEnabled {
                        model.action?()
                    }
                }) {
                    buttonContent()
                }
                .buttonStyle(PrismMaterialShapeButtonStyle(shape: Circle(), tint: nil))
                .disabled(!model.isEnabled)
                .opacity(model.isEnabled ? 1.0 : 0.45)
                .environment(\.colorScheme, .dark)
            case .capsule:
                Button(action: {
                    if model.isEnabled {
                        model.action?()
                    }
                }) {
                    buttonContent()
                }
                .buttonStyle(PrismMaterialShapeButtonStyle(shape: Capsule(), tint: nil))
                .disabled(!model.isEnabled)
                .opacity(model.isEnabled ? 1.0 : 0.45)
                .environment(\.colorScheme, .dark)
            case .standardButton:
                Button(action: {
                    if model.isEnabled {
                        model.action?()
                    }
                }) {
                    buttonContent(horizontalPadding: 0)
                }
                .buttonStyle(.bordered)
                .controlSize(.regular)
                .disabled(!model.isEnabled)
                .opacity(model.isEnabled ? 1.0 : 0.45)
                .environment(\.colorScheme, .dark)
            case .prominentButton:
                Button(action: {
                    if model.isEnabled {
                        model.action?()
                    }
                }) {
                    buttonContent(horizontalPadding: 0)
                }
                .buttonStyle(.borderedProminent)
                .tint(resolvedTint)
                .controlSize(.regular)
                .disabled(!model.isEnabled)
                .opacity(model.isEnabled ? 1.0 : 0.45)
                .environment(\.colorScheme, .dark)
            }
        }
    }
}

@objc public class PrismSwiftGlassHostView: NSView {
    private let model = PrismSwiftButtonModel()
    private let hostingView: NSHostingView<PrismSwiftGlassButtonView>

    @objc public override init(frame frameRect: NSRect) {
        self.hostingView = NSHostingView(rootView: PrismSwiftGlassButtonView(model: model))
        super.init(frame: frameRect)
        wantsLayer = true
        layer?.backgroundColor = NSColor.clear.cgColor

        hostingView.frame = bounds
        hostingView.autoresizingMask = [.width, .height]
        if #available(macOS 13.0, *) {
            hostingView.sizingOptions = []
        }
        hostingView.wantsLayer = true
        hostingView.layer?.backgroundColor = NSColor.clear.cgColor
        addSubview(hostingView)
    }

    @available(*, unavailable)
    required init?(coder: NSCoder) {
        fatalError("init(coder:) has not been implemented")
    }

    public override var isFlipped: Bool { true }

    public override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }

    public override func hitTest(_ point: NSPoint) -> NSView? {
        if isHidden || !model.isEnabled {
            return nil
        }
        let local = convert(point, from: superview)
        guard bounds.contains(local) else {
            return nil
        }
        return hostingView.hitTest(local) ?? hostingView
    }

    @objc public func configure(kind: PrismSwiftGlassKind,
                                title: String,
                                symbolName: String,
                                customImage: NSImage?,
                                tintColor: NSColor?,
                                glyphColor: NSColor?,
                                enabled: Bool,
                                action: (() -> Void)?) {
        if model.kind != kind { model.kind = kind }
        if model.title != title { model.title = title }
        if model.symbolName != symbolName { model.symbolName = symbolName }
        if model.customImage !== customImage { model.customImage = customImage }
        if model.tintColor != tintColor { model.tintColor = tintColor }
        if model.glyphColor != glyphColor { model.glyphColor = glyphColor }
        if model.isEnabled != enabled { model.isEnabled = enabled }
        model.action = action
    }

    @objc public func clearAction() {
        model.action = nil
    }
}
