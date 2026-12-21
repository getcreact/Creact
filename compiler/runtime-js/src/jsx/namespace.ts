import type * as React from "react";

import type {CrIntrinsicElementMap, CrKeyed} from "./types.js";

export type ElementType = React.JSX.ElementType;

export interface Element extends React.JSX.Element {}

export interface ElementClass extends React.JSX.ElementClass {}

export interface ElementAttributesProperty extends React.JSX.ElementAttributesProperty {}

export interface ElementChildrenAttribute extends React.JSX.ElementChildrenAttribute {}

export type LibraryManagedAttributes<C, P> = React.JSX.LibraryManagedAttributes<C, P>;

export interface IntrinsicAttributes extends CrKeyed {}

export interface IntrinsicClassAttributes<T> extends React.JSX.IntrinsicClassAttributes<T> {}

export interface IntrinsicElements extends CrIntrinsicElementMap {}
